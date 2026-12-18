#include "FluidJenda/FloatingVessel.h"
#include "VesselMass.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
namespace {
Point3 rimAt(Point3 p,double angle,double depth)
{
    return p+Point3{std::sin(angle),0,std::cos(angle)}*depth;
}
}
bool FloatingVessel::Start(VesselGeometry g,Point3 centre,double angle,
                           double velocity,double speed,OpenVessel::Rim edge,
                           OpenVessel::Exterior outside)
{
    VesselMass mass;
    OpenVessel initial;
    if (!mass.Measure(g) || !std::isfinite(velocity) || !std::isfinite(speed) ||
        !initial.Set(g,rimAt(centre,angle,mass.depth),angle,edge,outside)) return false;
    const double moment=g.dryMass*mass.SpecificInertia(g,mass.depth);
    const double radius=std::hypot(.5*g.width+g.wall,std::max(mass.depth,g.Height()-mass.depth));
    if (!(moment>0 && std::isfinite(moment+radius))) return false;
    inertia=moment; depth=mass.depth; reach=radius;
    rim=edge; exterior=outside; shape=g; cup=initial;
    state={centre,velocity,angle,speed};
    return true;
}

bool FloatingVessel::Step(ParticleLiquid& water,double dt,bool reserveLayer)
{
    if (!(inertia>0 && dt>=1.e-7 && dt<=.01 &&
          water.ContactRadius()*2<std::min(shape.width,shape.depth))) return false;
    FloatReading next=state;
    // Symplectic drift then kick. Both reactions come from the same
    // particle solve, evaluated about the translated centre of mass.
    const double dz=dt*state.velocity, da=dt*state.speed;
    if (!(std::abs(dz)+reach*std::abs(da)<=water.ContactRadius())) return false;
    next.centre.z+=dz;
    next.angle+=da;
    const auto lo=water.Lower(),hi=water.Upper();
    const double half=.5*shape.width+shape.wall;
    next.supportForce=next.supportTorque=0;
    if (reserveLayer) {
        const double floor=lo.z+water.Spacing();
        const double predictedZ=next.centre.z,predictedAngle=next.angle;
        // Project penetrating corners in the rigid body's mass metric.
        // The vertical normal has angular Jacobian -arm.x about Y.
        for (int iter=0;iter<24;++iter) {
            double gap=0,lever=0;
            const double c=std::cos(next.angle),s=std::sin(next.angle);
            for (double u:{-half,half}) for (double v:{depth-shape.Height(),depth}) {
                const double penetration=floor-(next.centre.z-u*s+v*c);
                if (penetration>gap) {gap=penetration;lever=-(u*c+v*s);}
            }
            if (gap<=1.e-12) break;
            const double correction=gap/(1./shape.dryMass+lever*lever/inertia);
            next.centre.z+=correction/shape.dryMass;
            next.angle+=correction*lever/inertia;
        }
        const double dv=(next.centre.z-predictedZ)/dt;
        const double dw=(next.angle-predictedAngle)/dt;
        if (!(std::abs(next.centre.z-state.centre.z)+reach*std::abs(next.angle-state.angle)
              <=water.ContactRadius())) return false;
        next.velocity+=dv;
        next.speed+=dw;
        next.supportForce=shape.dryMass*dv/dt;
        next.supportTorque=inertia*dw/dt;
    }
    OpenVessel trial;
    if (!trial.Set(shape,rimAt(next.centre,next.angle,depth),next.angle,rim,exterior)) return false;
    if (next.centre.y-half<lo.y || next.centre.y+half>hi.y) return false;
    for (double side:{-half,half}) for (double level:{-shape.Height(),0.}) {
        const auto p=trial.World({side,0,level});
        if (reserveLayer && p.z<lo.z+water.Spacing()-1.e-10) return false;
        if (p.x<lo.x || p.z<lo.z || p.x>hi.x || p.z>hi.z) return false;
    }
    trial.SetMotion(next.centre,{0,0,next.velocity},next.speed);
    if (!water.Step(dt,&trial)) return false;
    const double impulse=water.BoundaryImpulse().z;
    const double torque=water.BoundaryAngularImpulse(next.centre).y;
    next.waterForce=impulse/dt;
    next.waterTorque=torque/dt;
    next.velocity+=water.Gravity().z*dt+impulse/shape.dryMass;
    next.speed+=torque/inertia;
    state=next;
    cup=trial;
    return true;
}
}
