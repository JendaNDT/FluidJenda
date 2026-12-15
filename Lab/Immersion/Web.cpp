#include "Experiment.h"
#include <vector>

namespace {
Dip::Experiment demo;
constexpr int Width=32;
std::vector<double> history;
double buffer[Width+1300*4];

void snapshot(double* out)
{
    const auto& t=demo.tank;
    const auto& r=t.body.Read();
    out[0]=t.grid.time;
    out[1]=r.bottom+t.body.Geometry().Height();
    out[2]=demo.InCup()*1.e6;
    out[3]=t.grid.Volume()*1.e6;
    out[4]=r.buoyancy;
    out[5]=r.grip;
    out[6]=r.inflow*1.e6;
    out[7]=r.displaced*1.e6;
    out[8]=t.MeanStage();
    out[9]=demo.Free()?1.:0.;
    out[10]=r.weight;
    out[11]=demo.angle;
    out[12]=demo.landed*1.e6;
    out[13]=demo.returning?demo.drops.Volume()*1.e6-out[2]:0;
    out[14]=static_cast<double>(demo.drops.Particles().size());
    out[15]=t.maxError*1.e6;
    for (int i=0;i<16;++i) out[16+i]=t.Stage(i);
}
}
extern "C" {
int prepare(int mm,int travel,int dwell,int release)
{
    if (mm< -30 || mm>50 || travel<8 || travel>24 || dwell<2 || dwell>12) return 0;
    const Dip::Motion path{(200.+mm)/1000.,travel/10.,dwell/10.};
    if (!demo.Begin(path,release!=0)) return 0;
    const int frames=demo.end/10+1;
    history.resize(frames*Width);
    for (int i=0;i<frames;++i) {
        while (demo.tank.tick<10*i) if (!demo.DipStep()) return 0;
        snapshot(history.data()+Width*i);
    }
    return frames;
}
const double* rows() { return history.data(); }
int startPour() { return demo.Pour()?1:0; }
const double* nextPour()
{
    for (int i=0;i<10;++i) if (!demo.PourStep()) return nullptr;
    snapshot(buffer);
    const Carry::Cup cup({Dip::Side*.5+.05,Dip::Side*.5,Dip::High},demo.angle);
    int index=Width;
    for (const auto& a:demo.drops.Particles()) {
        buffer[index++]=a.position.x;
        buffer[index++]=a.position.y;
        buffer[index++]=a.position.z;
        buffer[index++]=cup.Contains(a.position)?1.:0.;
    }
    return buffer;
}
}
