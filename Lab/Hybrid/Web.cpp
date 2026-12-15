#include "Carry.h"

namespace {
Carry::Demo demo;
constexpr int Header=20;
double buffer[Header+Carry::Columns*Carry::Rows+700*4];
}

extern "C" {
int prepare(int layers,int location)
{
    if (location<0 || location>2) return 0;
    constexpr double target[]{.65,.69,.75};
    return demo.Reset(layers,target[location])?1:0;
}
int scoop()
{
    return demo.Scoop()?1:0;
}
int advance(double target,int steps)
{
    if (steps<1 || steps>60) return 0;
    for (int i=0;i<steps;++i) if (!demo.Step(target)) return 0;
    return demo.tick;
}
const double* snapshot()
{
    const auto t=demo.Measure();
    buffer[0]=demo.Time();
    buffer[1]=demo.cup.local.angle;
    buffer[2]=demo.cup.lip.x;
    buffer[3]=demo.cup.lip.z;
    buffer[4]=t.left*1e6;
    buffer[5]=t.inCup*1e6;
    buffer[6]=t.air*1e6;
    buffer[7]=t.right*1e6;
    buffer[8]=demo.maxVolumeError*1e6;
    buffer[9]=demo.maxImpulseError;
    buffer[10]=demo.loaded*1e6;
    buffer[11]=demo.dropped*1e6;
    buffer[12]=demo.landed.x;
    buffer[13]=demo.landed.y;
    buffer[14]=demo.landed.z;
    buffer[15]=static_cast<double>(demo.liquid.Particles().size());
    buffer[16]=demo.destination;
    buffer[17]=demo.initial*1e6;
    buffer[18]=demo.layers*100;
    buffer[19]=demo.taken.x;
    int i=Header;
    for (const auto& cell:demo.grid.cells) buffer[i++]=cell.water.h;
    for (const auto& a:demo.liquid.Particles()) {
        buffer[i++]=a.position.x;
        buffer[i++]=a.position.y;
        buffer[i++]=a.position.z;
        buffer[i++]=demo.cup.Contains(a.position)?1.:0.;
    }
    return buffer;
}
}
