#include "Bypass.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace Bypass;
using Lab::Drive;
using Lab::Valley;

struct Journey {
    // This control follows the existing stopping rule on native solver steps.
    Drive control;
    double startY=Drive::Start;
    // The independent probe keeps going for all twelve seconds.
    std::vector<Sample> samples;
};

// The front right wheel at the fine-grid peak in the original experiment.
// Sample the same physical square on every tick, even before the wave arrives.
bool gauge(const Valley& v,std::ostream& out)
{
    const auto& f=v.field;
    if (f.dx!=.125) return false;
    double bed=0,h=0;
    for (int j:{186,187}) for (int i:{808,809}) {
        const auto& c=f.cells[j*f.nx+i]; // [101,101.25) x [23.25,23.5)
        bed+=.25*c.bed;
        h+=.25*c.water.h;
    }
    out << v.tick << ',' << f.steps << ',' << f.retries << ',' << v.initial << ','
        << f.Volume() << ',' << f.lost << ',' << f.crossed << ',' << bed << ',' << h << '\n';
    if (v.tick%50==0) out.flush();
    return out.good();
}

bool run(Valley& valley,const std::filesystem::path& folder,std::ostream* wave=nullptr)
{
    const auto& water=valley.field;
    if (valley.breachStart!=0 || valley.roadCm!=0 || valley.tick>First) return false;
    if (wave) {
        *wave << std::setprecision(17)
              << "tick,steps,retries,initial_m3,stored_m3,lost_m3,crossed_m3,bed_m,depth_m\n";
        if (!gauge(valley,*wave)) return false;
    }
    const auto advance=[&](const Valley::Observer& observe) {
        if (!valley.Tick(observe) || water.time!=valley.tick*.1 ||
            !(std::abs(water.Volume()+water.lost-valley.initial)<1e-7)) return false;
        if (wave && !gauge(valley,*wave)) return false;
        if (valley.tick%50==0)
            std::cerr << water.dx << " m: " << valley.tick/10 << " s, " << water.steps << " steps\n";
        return true;
    };
    while (valley.tick<First) if (!advance({})) return false;
    Strip previous,current;
    if (!previous.Capture(water)) return false;
    std::array<Journey,Last-First+1> trips;
    auto record=[&](const Strip& a,const Strip& b,int index) {
        const double time=index/(10.*PerTick);
        for (int tick=First;tick<=Last && tick*PerTick<=index;++tick) {
            const int elapsed=index-tick*PerTick;
            if (elapsed>Duration) continue;
            auto& data=trips[tick-First].samples;
            if (static_cast<int>(data.size())!=elapsed ||
                !Measure(a,b,time,elapsed,data.emplace_back())) return false;
        }
        return true;
    };
    int index=First*PerTick;
    if (!record(previous,previous,index++)) return false;
    while (valley.tick<Last+Duration/PerTick) {
        const int tick=valley.tick;
        if (tick<=Last) {
            auto& trip=trips[tick-First];
            trip.samples.reserve(Duration+1);
            trip.control={Drive::Moving,1,0,Drive::Start,0,water.time,0};
            if (!valley.CheckWheels(trip.control)) return false;
        }
        const double end=(tick+1)*.1;
        if (!advance([&](const FluidJenda::Flow& f) {
            if (!current.Capture(f) || current.time<=previous.time) return false;
            while (index/(10.*PerTick)<=current.time)
                if (!record(previous,current,index++)) return false;
            std::swap(previous,current);
            for (auto& trip:trips) {
                auto& car=trip.control;
                if (car.phase!=Drive::Moving) continue;
                if (!car.Advance(trip.startY,tick*.1,end,f.time,f.dx,
                                 [&]() {return valley.CheckWheels(car);})) return false;
                if (f.time==end) trip.startY=car.y;
            }
            return true;
        })) return false;
    }
    const std::string id=water.dx==.25?"250":"125";
    std::ofstream trace(folder/("wheels-"+id+".csv")),controls(folder/("controls-"+id+".csv"));
    controls << std::setprecision(17) << "start_tick,dx_m,stopped,peak_m,peak_s,wheel\n";
    trace << std::setprecision(17) << "start_tick,elapsed_step";
    for (const auto* wheel:{"fl","fr","rl","rr"})
        for (const auto* method:{"cell","linear","area"}) trace << ',' << wheel << '_' << method << "_m";
    trace << '\n';
    for (int tick=First;tick<=Last;++tick) {
        const auto& trip=trips[tick-First];
        const auto& car=trip.control;
        if ((car.phase!=Drive::Stopped && car.phase!=Drive::Arrived) ||
            trip.samples.size()!=Duration+1) return false;
        controls << tick << ',' << water.dx << ',' << (car.phase==Drive::Stopped) << ','
                 << car.peak << ',' << car.peakTime << ',' << car.wheel << '\n';
        int step=0;
        for (const auto& sample:trip.samples) {
            trace << tick << ',' << step++;
            for (const auto& wheel:sample) for (double h:wheel) trace << ',' << h;
            trace << '\n';
        }
    }
    controls.flush();
    trace.flush();
    return controls.good() && trace.good();
}
}

int main(int argc,char** argv)
{
    if (argc==4 && std::string_view(argv[1])=="--bed") {
        const std::string_view mode=argv[2];
        if (mode!="parent" && mode!="fine") return 2;
        const auto folder=std::filesystem::path(argv[3])/argv[2];
        std::filesystem::create_directories(folder);
        std::ofstream wave(folder/"wave.csv");
        Valley v(8);
        if (!wave || (mode=="parent" && !InheritBed(v))) return 1;
        v.Breach();
        if (!run(v,folder,&wave)) return 1;
        wave.flush();
        return wave.good()?0:1;
    }
    if (argc!=2 || std::string_view(argv[1])=="--bed") {
        std::cerr << "Usage: BypassRuns [--bed fine|parent] output-directory\n";
        return 2;
    }
    std::filesystem::create_directories(argv[1]);
    for (int res:{4,8}) {
        Valley valley(res);
        valley.Breach();
        if (!run(valley,argv[1])) return 1;
    }
    return 0;
}
