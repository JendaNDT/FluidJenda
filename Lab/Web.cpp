#include "Channel.h"
#include "Underpass.h"
#include "Surface.h"
#include "Forecast.h"
#include <memory>

namespace
{
std::unique_ptr<Lab::Valley> sim;
std::unique_ptr<Lab::ValleyForecast> forecast;
std::vector<std::uint8_t> bytes;
double metrics[30];
// Full 12.5 cm runs are offline measurements. Keep the existing memory
// budget for the map, live solver, worker and phone checkpoints.
constexpr int LiveResolution=4;
constexpr int LiveCells=Lab::Valley::Width*Lab::Valley::Height*LiveResolution*LiveResolution;
float map[LiveCells*4];
}

extern "C"
{
const double* tracks(int moisture,int passes,int litres,int connected)
{
    if (moisture<0 || moisture>1 || passes<0 || passes>25 || litres<0 || litres>450) return nullptr;
    Lab::Ruts road;
    for (int n=0;n<passes;++n) for (int s=0;s<2;++s) {
        if (!road.Pass(s,0,10,{true,4000,.02,.1},moisture)) return nullptr;
        road.Unload(s);
    }
    if (!road.Fill(0,litres*.001)) return nullptr;
    if (connected) road.Equalize();
    static double r[8];
    r[0]=-road.tracks[0][0].Support();
    r[1]=road.BankVolume(0)+road.BankVolume(1);
    r[2]=road.Volume(0)+road.Volume(1);
    r[3]=road.overflow;
    for (int s=0;s<2;++s) {
        r[4+s]=road.water[s];
        r[6+s]=road.water[s]?std::max(0.,road.Level(s)-road.tracks[s][0].Support()):0;
    }
    return r;
}
// Separate state and output. A weather query must not mutate the valley.
const double* underpass(int mode,int capacity,int high,int flap,int pump)
{
    using Lab::Underpass;
    static double trace[(Underpass::Duration+1)*Underpass::Fields];
    Underpass scene(mode,capacity,high!=0,flap!=0,pump!=0);
    for (int i=0;i<=Underpass::Duration;++i) {
        if (i && !scene.Next()) return nullptr;
        const auto row=scene.Read();
        std::copy(row.begin(),row.end(),trace+i*Underpass::Fields);
    }
    return trace;
}
// The optional local study runs in a separate worker/wasm instance. It
// never modifies the caller's full valley or its checkpoint.
const double* fordStep(double rate, int mode)
{
    // One instance per job. A run cannot switch beds or time steps mid-wave.
    using Lab::Channel;
    if (mode<0 || mode>2) return nullptr;
    static const int initial=mode;
    if (mode!=initial) return nullptr;
    static Channel local(8,Channel::Extent::Local,mode==0?Channel::Bed::Native:Channel::Bed::Parent25,
                         mode==2?Channel::Timing::Fixed4ms:Channel::Timing::Adaptive);
    if (local.tick>=600 || !local.Tick(rate)) return nullptr;
    metrics[0]=local.ford;
    metrics[1]=local.routes[0].closed;
    metrics[2]=local.routes[1].closed;
    metrics[3]=local.field.Volume()+local.field.lost-local.field.added;
    metrics[4]=local.field.added;
    return metrics;
}
void reset(int resolution)
{
    sim=std::make_unique<Lab::Valley>(resolution<=LiveResolution?resolution:1);
}
int advance(int n)
{
    for(int i=0;i<n;++i) if (!sim->Tick()) return 0;
    return 1;
}
void gate(int percent) { sim->Open(percent/100.); }
void breach() { sim->Breach(); }
void ramp(int percent) { sim->Ramp(percent/100.); }
void pulse() { sim->Pulse(); }
int road(int cm, int pipe) { return sim->SetRoad(cm,pipe!=0); }
int drive(int route, int profile) { return sim->StartDrive(route,profile); }
int pack() {
    bytes=sim->Encode();
    return static_cast<int>(bytes.size());
}
std::uint8_t* buffer(int size) {
    if (size<1 || size>24*LiveCells+256) return nullptr;
    bytes.resize(static_cast<std::size_t>(size));
    return bytes.data();
}
int unpack() {
    auto restored=Lab::Valley::Decode(bytes,LiveResolution);
    if (!restored) return 0;
    sim=std::move(restored);
    return 1;
}
// A worker supplies the checkpoint via buffer(). It never needs a live sim.
int forecastStart()
{
    forecast.reset();
    auto copy=Lab::Valley::Decode(bytes,LiveResolution);
    if (!copy || copy->drive.phase==Lab::Drive::Moving) return 0;
    forecast=std::make_unique<Lab::ValleyForecast>(std::move(*copy));
    return Lab::RouteForecast::Horizon;
}

const double* forecastStep()
{
    if (!forecast || !forecast->Step()) return nullptr;
    metrics[0]=forecast->Elapsed();
    if (forecast->Elapsed()==Lab::RouteForecast::Horizon) {
        double* out=metrics+1;
        for (int p=0;p<2;++p) for (int r=0;r<2;++r) {
            const auto* prediction=forecast->Result(r,p);
            if (!prediction) return nullptr;
            const auto& d=prediction->car;
            *out++=d.phase==Lab::Drive::Stopped;
            *out++=prediction->endTime;
            *out++=d.y-Lab::Drive::Start;
            *out++=d.peak;
            *out++=d.peakTime;
            *out++=d.wheel;
        }
    }
    return metrics;
}
const double* measure()
{
    const auto& v=*sim;
    metrics[0]=v.field.time;
    metrics[1]=v.gaugeA;
    metrics[2]=v.ford;
    metrics[3]=v.bypass;
    metrics[4]=v.field.Volume();
    metrics[5]=v.field.lost;
    metrics[6]=v.initial;
    metrics[7]=v.discharge;
    metrics[8]=v.gate;
    metrics[9]=v.breachStart;
    for(int p=0;p<2;++p) for(int r=0;r<2;++r) metrics[10+p*2+r]=v.routes[p][r].closed;
    metrics[14]=static_cast<double>(v.field.steps);
    metrics[15]=v.field.added;
    metrics[16]=v.target;
    metrics[17]=v.closeAt*.1;
    metrics[18]=v.roadCm;
    metrics[19]=v.culvert;
    metrics[20]=v.pipeFlow;
    metrics[21]=v.pipeVolume;
    metrics[22]=v.drive.phase;
    metrics[23]=v.drive.route;
    metrics[24]=v.drive.profile;
    metrics[25]=v.drive.y;
    metrics[26]=v.drive.peak;
    metrics[27]=v.drive.peakTime;
    metrics[28]=v.drive.wheel;
    metrics[29]=v.field.nx;
    return metrics;
}
const float* terrain()
{
    float* dest=map;
    for(const auto& c:sim->field.cells) {
        const auto w=c.water;
        *dest++=static_cast<float>(c.bed);
        *dest++=static_cast<float>(w.h);
        *dest++=static_cast<float>(w.h>.002?w.qx/w.h:0.);
        *dest++=static_cast<float>(w.h>.002?w.qy/w.h:0.);
    }
    return map;
}
}
