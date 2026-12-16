#include "Tank.h"
#include <algorithm>

namespace {
using namespace Spill;
ParticleLiquid liquid;
HingedVessel body;
int ticks=0;
constexpr double hz=480.;
constexpr int width=12;
double view[width+4*1200];

const double* capture(double force,double torque)
{
    const auto& r=body.Read();
    int inside=0,low=0,ptr=width;
    for (const auto& a:liquid.Particles()) {
        const auto p=a.position;
        const auto q=body.Boundary().Local(p);
        const bool in=inCup(q);
        if (in) ++inside;
        if (p.z<.05) ++low;
        if (std::abs(q.y)<.015001) {
            view[ptr++]=p.x*1000.;
            view[ptr++]=p.z*1000.;
            view[ptr++]=(q.y+.015)*8000.;
            view[ptr++]=in?2.:p.z<.05?0.:1.;
        }
    }
    view[0]=liquid.Time();
    view[1]=r.angle/rad;
    view[2]=inside;
    view[3]=double(liquid.Particles().size())-inside-low;
    view[4]=low;
    view[5]=body.Boundary().RetentionLimit()*1.e6;
    view[6]=torque;
    view[7]=r.released;
    view[8]=r.speed;
    view[9]=force;
    view[10]=r.driveTorque;
    view[11]=(ptr-width)/4;
    return view;
}
}
extern "C" {
const double* start(int ml)
{
    if (ml!=0 && ml!=600 && ml!=1100) return nullptr;
    if (!body.Start({},{}) || !seed(body.Boundary(),liquid,10,ml)) return nullptr;
    ticks=0;
    return capture(0,0);
}
// A speed-limited hand follows the dial until released. The dial has no
// influence on the free body. Split a tick if a fast droplet needs it.
const double* advance(double degrees,int release,int count)
{
    if (!(degrees>=-65 && degrees<=65) || count<1 || count>16 || ticks>hz*3600)
        return nullptr;
    double force=0,torque=0;
    for (int k=0;k<count;++k) {
        const double finish=(ticks+1)/hz;
        while (finish-liquid.Time()>1.e-12) {
            double dt=finish-liquid.Time();
            for (;;) {
                const auto& r=body.Read();
                const double speed=std::clamp(10.*(degrees*rad-r.angle),-1.2,1.2);
                const double change=std::clamp(speed-r.speed,-12.*dt,12.*dt);
                if (release?body.Release(liquid,dt):body.Drive(liquid,dt,r.angle+dt*(r.speed+change)))
                    break;
                dt*=.5;
                if (dt<1.e-6) return nullptr;
            }
            force+=liquid.BoundaryImpulse().z;
            torque+=body.Read().waterTorque*dt;
        }
        ++ticks;
    }
    return capture(force*hz/count,torque*hz/count);
}
}
