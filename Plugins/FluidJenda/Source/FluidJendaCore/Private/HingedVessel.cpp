#include "FluidJenda/HingedVessel.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
namespace {
Point3 opening(const HingeSettings& h,double angle)
{
    return h.pivot+Point3{std::sin(angle),0,std::cos(angle)}*h.belowRim;
}
double square(double x) { return x*x; }
}
bool HingedVessel::Start(VesselGeometry g,HingeSettings h,double angle,double speed)
{
    OpenVessel initial;
    if (!(h.belowRim>=0 && h.belowRim<=g.Height() && h.extraInertia>=0 &&
          h.damping>=0 && std::isfinite(h.damping) && g.dryMass>0 && std::isfinite(speed)) ||
        !initial.Set(g,opening(h,angle),angle,h.edge)) return false;
    // Subtract the empty cavity from a homogeneous solid rectangular prism.
    const double outer=g.Area()*g.Height(),inner=g.Capacity();
    if (!(outer>inner)) return false;
    const auto specific=[&](double width,double height) {
        return (square(width)+square(height))/12.+square(.5*height-h.belowRim);
    };
    const double body=(outer*specific(g.width+2*g.wall,g.Height())-
                       inner*specific(g.width,g.depth))/(outer-inner);
    const double centre=.5*(outer*g.Height()-inner*g.depth)/(outer-inner);
    const double total=h.extraInertia+g.dryMass*body;
    const double radius=std::hypot(.5*g.width+g.wall,std::max(h.belowRim,g.Height()-h.belowRim));
    if (!(total>0 && body>0 && centre>0 && centre<g.Height()) ||
        !std::isfinite(total+radius)) return false;
    hinge=h; shape=g; cup=initial;
    inertia=total; depth=centre; reach=radius;
    state={angle,speed};
    return true;
}

bool HingedVessel::Drive(ParticleLiquid& water,double dt,double angle)
{
    return Advance(water,dt,angle,false);
}

bool HingedVessel::Release(ParticleLiquid& water,double dt)
{
    return Advance(water,dt,state.angle+dt*state.speed,true);
}

bool HingedVessel::Advance(ParticleLiquid& water,double dt,double angle,bool released)
{
    if (!(inertia>0 && dt>=1.e-7 && dt<=.01 && std::isfinite(angle) &&
          std::abs(angle-state.angle)*reach<=water.ContactRadius() &&
          water.ContactRadius()*2<std::min(shape.width,shape.depth))) return false;
    OpenVessel trial;
    if (!trial.Set(shape,opening(hinge,angle),angle,hinge.edge)) return false;
    HingeReading next;
    next.angle=angle;
    next.released=released;
    const auto gravity=water.Gravity();
    const double arm=hinge.belowRim-depth;
    next.weightTorque=shape.dryMass*arm*(std::cos(angle)*gravity.x-std::sin(angle)*gravity.z);
    const double denominator=inertia+dt*hinge.damping;
    if (!std::isfinite(denominator+std::abs(next.weightTorque)+std::abs(state.speed)*inertia) ||
        !water.Step(dt,&trial)) return false;
    const double kick=water.BoundaryAngularImpulse(hinge.pivot).y;
    next.waterTorque=kick/dt;
    if (released)
        next.speed=(inertia*state.speed+kick+dt*next.weightTorque)/denominator;
    else
        next.speed=(angle-state.angle)/dt;
    next.bearingTorque=-hinge.damping*next.speed;
    if (!released)
        next.driveTorque=inertia*(next.speed-state.speed)/dt-
                         next.weightTorque-next.waterTorque-next.bearingTorque;
    cup=trial;
    state=next;
    return true;
}
}
