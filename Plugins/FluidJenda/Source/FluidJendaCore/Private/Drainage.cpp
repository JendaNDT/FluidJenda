#include "FluidJenda/Drainage.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda
{
bool Drain(DrainageState& state,const DrainageInput& in,double dt)
{
    auto s=state;
    for (double x:{dt,in.roof,in.ground,in.coverage,in.rain,in.supply,in.soilCapacity,
                   in.infiltration,in.evaporation,in.grate,in.shaftCapacity,in.pipe,in.pump,
                   s.surface,s.soil,s.shaft,s.rain,s.external,s.reverse,s.evaporated,s.pumped,s.outfall})
        if (x<0 || !std::isfinite(x)) return false;
    if (dt==0 || in.coverage>1 || s.soil>in.soilCapacity || s.shaft>in.shaftCapacity) return false;
    const double rain=in.rain*dt*in.coverage;
    const double fromGround=rain*in.ground;
    const double soak=std::min({fromGround,in.infiltration*dt*in.ground*in.coverage,in.soilCapacity-s.soil});
    s.soil+=soak;
    const double vapor=std::min(s.soil,in.evaporation*dt*in.ground);
    s.soil-=vapor;
    s.evaporated+=vapor;
    s.rain+=fromGround+rain*in.roof;
    s.external+=dt*in.supply;
    s.surface+=rain*in.roof+(fromGround-soak)+dt*in.supply;
    // A prescribed high river prevents gravity outflow. Without a check
    // valve it drives the same pipe backwards. Excess resurfaces at the grate.
    const double reverse=in.backwater && !in.valve?dt*in.pipe:0;
    s.reverse+=reverse;
    s.shaft+=reverse;
    const double gravity=in.backwater?0:dt*in.pipe;
    const double pump=dt*in.pump;
    const double request=std::min(s.surface,in.grate*dt);
    const double accepted=std::min(request,std::max(0.,in.shaftCapacity-s.shaft+gravity+pump));
    s.surface-=accepted;
    s.shaft+=accepted;
    const double gravityOut=std::min(s.shaft,gravity);
    s.shaft-=gravityOut;
    s.outfall+=gravityOut;
    const double pumped=std::min(s.shaft,pump);
    s.shaft-=pumped;
    s.pumped+=pumped;
    const double overflow=std::max(0.,s.shaft-in.shaftCapacity);
    s.surface+=overflow;
    s.shaft=std::min(s.shaft,in.shaftCapacity);
    if (overflow>0 || accepted<request)
        s.limit=in.backwater?DrainLimit::River:DrainLimit::Network;
    else s.limit=s.surface>0?DrainLimit::Grate:DrainLimit::None;
    if (!std::isfinite(s.Residual(0))) return false;
    state=s;
    return true;
}
}
