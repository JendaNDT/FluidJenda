#include "FluidJenda/FreeVessel.h"
#include "VesselMass.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace FluidJenda {
namespace {
double dot3(Point3 a,Point3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
Point3 cross3(Point3 a,Point3 b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
constexpr Point3 vertical{0,0,1};
constexpr Point3 normals[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
double distanceToFace(Point3 p,Point3 lo,Point3 hi,int i)
{
    return dot3(p-(i%2?hi:lo),normals[i]);
}
Point3 cornerOf(const VesselGeometry& g,int i)
{
    const double r=.5*g.width+g.wall;
    return {(i&1)?r:-r,(i&2)?r:-r,(i&4)?0.:-g.Height()};
}
}
bool VesselRotation::Normalize()
{
    const double n=std::sqrt(w*w+x*x+y*y+z*z);
    if (!(n>1.e-14 && std::isfinite(n))) return false;
    w/=n;x/=n;y/=n;z/=n;
    return true;
}
VesselRotation VesselRotation::Vector(Point3 v)
{
    const double angle=std::sqrt(v.SquaredLength());
    const double k=angle<1.e-12?.5:std::sin(.5*angle)/angle;
    return {std::cos(.5*angle),v.x*k,v.y*k,v.z*k};
}
VesselRotation VesselRotation::operator*(VesselRotation q) const
{
    return {w*q.w-x*q.x-y*q.y-z*q.z,w*q.x+x*q.w+y*q.z-z*q.y,
            w*q.y-x*q.z+y*q.w+z*q.x,w*q.z+x*q.y-y*q.x+z*q.w};
}
Point3 VesselRotation::Rotate(Point3 v) const
{
    const Point3 u{x,y,z};
    const auto t=cross3(u,v)*2.;
    return v+t*w+cross3(u,t);
}
Point3 VesselRotation::Inverse(Point3 p) const {return VesselRotation{w,-x,-y,-z}.Rotate(p);}

bool FreeVessel::Start(VesselGeometry g,Point3 centre,VesselRotation q,
                       Point3 velocity,Point3 spin,double platform,
                       OpenVessel::Exterior outside)
{
    VesselMass m;
    OpenVessel test;
    if (!test.Set(g,{},0,OpenVessel::Rim::Flush,outside) || !m.Measure(g) || !q.Normalize() ||
        !(platform>=0 && std::isfinite(platform+centre.SquaredLength()+
            velocity.SquaredLength()+spin.SquaredLength()))) return false;
    const double a=g.dryMass*m.SpecificInertia(g,m.depth);
    const double b=g.dryMass*(m.outer*g.Area()-m.inner*g.width*g.width)/(6*(m.outer-m.inner));
    const auto axis=q.Rotate(vertical);
    const auto L=spin*a+axis*((b-a)*dot3(spin,axis));
    const double radius=std::hypot(std::sqrt(g.Area()*.5),std::max(m.depth,g.Height()-m.depth));
    if (!(a>0 && b>0 && std::isfinite(a+b+L.SquaredLength()+radius))) return false;
    transverse=a;axial=b;depth=m.depth;shape=g;local=test;deck=platform;reach=radius;
    state={centre,velocity,L,spin,q,{},{},{},{}};
    return true;
}

Point3 FreeVessel::World(Point3 p) const
{
    return state.centre+state.rotation.Rotate(p+vertical*depth);
}
Point3 FreeVessel::Local(Point3 p) const
{
    return state.rotation.Inverse(p-state.centre)-vertical*depth;
}
bool FreeVessel::Contains(Point3 p) const {return local.Contains(Local(p));}
bool FreeVessel::Project(Point3& p,double r) const
{
    const auto prior=Local(p);
    auto q=prior;
    if (!local.Project(q,r)) return false;
    // Do not round-trip distant, untouched particles at domain faces.
    if ((q-prior).SquaredLength()>0) p=World(q);
    return true;
}
ViscousWall FreeVessel::ShearAt(Point3 p,double d) const
{
    auto wall=local.ShearAt(Local(p),d);
    wall.normal=state.rotation.Rotate(wall.normal);
    wall.velocity=state.velocity+cross3(state.omega,p-state.centre);
    return wall;
}
WallSample FreeVessel::SupportAt(Point3 p,double d) const
{
    auto w=local.SupportAt(Local(p),d);
    w.push=state.rotation.Rotate(w.push);
    return w;
}
Point3 FreeVessel::InverseInertia(Point3 L) const
{
    const auto axis=state.rotation.Rotate(vertical);
    return L*(1./transverse)+axis*(dot3(L,axis)*(1./axial-1./transverse));
}

bool FreeVessel::Drift(double dt,Point3 lo,Point3 hi)
{
    state.centre=state.centre+state.velocity*dt;
    // Free symmetric top. Precess about fixed world momentum and spin about
    // the local symmetry axis. Both factors are exact during torque-free drift.
    const auto L=state.angularMomentum;
    const double spin=dot3(L,state.rotation.Rotate(vertical))*(1./axial-1./transverse);
    state.rotation=VesselRotation::Vector(L*(dt/transverse))*state.rotation*
                   VesselRotation::Vector(vertical*(spin*dt));
    if (!state.rotation.Normalize()) return false;
    // Split position projection, separate from the velocity impulses below.
    for (int iter=0;iter<8;++iter) {
        Point3 translation,rotation,linear,angular;
        Solve(lo,hi,0,translation,rotation,linear,angular);
        if (linear.SquaredLength()==0 && angular.SquaredLength()==0) {
            for (int i=0;i<8;++i) for (int j=0;j<6;++j)
                if (distanceToFace(World(cornerOf(shape,i)),lo,hi,j)<-1.e-10) return false;
            return true;
        }
        state.centre=state.centre+translation;
        state.rotation=VesselRotation::Vector(InverseInertia(rotation))*state.rotation;
        if (!state.rotation.Normalize()) return false;
    }
    return false;
}

void FreeVessel::Solve(Point3 lo,Point3 hi,double dt,Point3& velocity,Point3& momentum,
                       Point3& impulse,Point3& torque) const
{
    // Close a submillimetre gap only as fast as the next drift allows.
    // This lets nearly coplanar corners share the normal reaction.
    struct Contact {Point3 n,lever;double mass,lambda,bias;};
    std::array<Contact,48> list{};
    int count=0;
    for (int i=0;i<8;++i) {
        const auto p=World(cornerOf(shape,i));
        for (int j=0;j<6;++j) {
            const double gap=distanceToFace(p,lo,hi,j);
            if (gap>=(dt==0?-1.e-10:1.e-4)) continue;
            const auto n=normals[j],lever=cross3(p-state.centre,n);
            list[count++]={n,lever,1./(1./shape.dryMass+dot3(lever,InverseInertia(lever))),0,
                           dt==0?gap:std::max(0.,gap-1.e-10)/dt};
        }
    }
    impulse=torque={};
    for (int iter=0;iter<36;++iter) {
        double change=0;
        for (int i=0;i<count;++i) {
            auto& c=list[i];
            const double speed=dot3(c.n,velocity)+dot3(c.lever,InverseInertia(momentum));
            const double step=std::max(-c.lambda,-(speed+c.bias)*c.mass);
            c.lambda+=step;
            change=std::max(change,std::abs(step));
            velocity=velocity+c.n*(step/shape.dryMass);
            momentum=momentum+c.lever*step;
            impulse=impulse+c.n*step;
            torque=torque+c.lever*step;
        }
        if (change<1.e-13) break;
    }
}

bool FreeVessel::Step(ParticleLiquid& water,double dt)
{
    auto lo=water.Lower();
    const auto hi=water.Upper();
    lo.z+=deck;
    const double travel=dt*(std::sqrt(state.velocity.SquaredLength())+reach*std::sqrt(state.omega.SquaredLength()));
    if (!(transverse>0 && dt>=1.e-7 && dt<=.01 && lo.z<hi.z && travel<=water.ContactRadius() &&
          water.ContactRadius()*2<std::min(shape.width,shape.depth))) return false;
    for (int i=0;i<8;++i) {
        const auto p=World(cornerOf(shape,i));
        for (int j=0;j<6;++j) if (distanceToFace(p,lo,hi,j)<-1.e-9) return false;
    }
    FreeVessel trial=*this;
    if (!trial.Drift(dt,lo,hi)) return false;
    for (int i=0;i<8;++i) {
        const auto q=cornerOf(shape,i);
        if ((trial.World(q)-World(q)).SquaredLength()>water.ContactRadius()*water.ContactRadius()) return false;
    }
    if (!water.Step(dt,&trial)) return false;
    auto& r=trial.state;
    r.waterImpulse=water.BoundaryImpulse();
    r.waterAngularImpulse=water.BoundaryAngularImpulse(r.centre);
    r.velocity=r.velocity+water.Gravity()*dt+r.waterImpulse*(1./shape.dryMass);
    r.angularMomentum=r.angularMomentum+r.waterAngularImpulse;
    trial.Solve(lo,hi,dt,r.velocity,r.angularMomentum,r.contactImpulse,r.contactAngularImpulse);
    r.omega=trial.InverseInertia(r.angularMomentum);
    state=r;
    return true;
}
}
