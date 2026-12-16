#include "Tank.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace Spill;
void check(bool pass,const char* why)
{
    if (!pass) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double x,double expected,double tol=1.e-12)
{
    if (!(std::abs(x-expected)<=tol)) {
        std::cerr<<x<<" vs "<<expected<<" tolerance "<<tol<<'\n';std::exit(1);
    }
}
void same(Point3 a,Point3 b)
{
    near(a.x,b.x);near(a.y,b.y);near(a.z,b.z);
}
void lip()
{
    using Rim=OpenVessel::Rim;
    for (double phi:{0.,-30.*rad,45.*rad,60.*rad}) {
        for (auto edge:{Rim::Sphere,Rim::Flush,Rim::FlushPressure}) {
            constexpr double r=.0048;
            OpenVessel cup;
            check(cup.Set({},{.21,.17,.22},phi,edge),"pose");
            const auto project=[&](Point3 q) {
                auto p=cup.World(q);
                check(cup.Project(p,r),"contact");
                auto second=p;
                check(cup.Project(second,r),"second contact");
                same(p,second);
                return cup.Local(p);
            };
            const double crown=edge==Rim::Sphere?r:0.;
            near(project({.054,0,crown-.001}).z,crown);
            near(project({.049,0,-.02}).x,.05-r);
            near(project({-.059,0,-.02}).x,-.058-r);
            near(project({0,0,-.129}).z,-.13+r);
            same(project({0,0,0}),{});
            const double cap=crown-r;
            const auto q=project({.048,0,cap+.002});
            near(std::hypot(q.x-.05,q.z-cap),r);
            check(q.x<.05 && q.z<crown,"rounded lip");
            near(cup.VolumeBelow(.22-.05*std::abs(std::sin(phi))),cup.RetentionLimit());
        }
    }
}
void impulse()
{
    // One stationary particle offset to the right of the axle. Its full
    // weight passes through the base with a known moment arm.
    ParticleSettings s;
    s.spacing=.01;s.lower={.05,.02,.025};
    ParticleLiquid water;
    HingedVessel cup;
    HingeSettings mount;
    check(cup.Start({},mount),"init");
    const auto p=cup.Boundary().World({.03,0,-.13+.0048});
    check(water.Reset(s,{{p,{}}}),"single");
    constexpr double dt=.002,weight=.001*9.81;
    check(cup.Drive(water,dt,0),"held");
    near(water.BoundaryImpulse().z,-weight*dt);
    same(water.BoundaryAngularImpulse(p),{});
    same(water.BoundaryAngularImpulse(mount.pivot),{0,.03*weight*dt,0});
    near(cup.Read().waterTorque,.03*weight);
    near(cup.Read().driveTorque,-.03*weight);
    check(cup.Release(water,dt),"released");
    near(cup.Read().driveTorque,0.);
    near(cup.Read().speed,.03*weight*dt/(cup.Inertia()+dt*mount.damping));
    check(cup.Release(water,dt) && cup.Read().angle>0,"feedback into next pose");
    check(water.Step(dt),"decoupled");
    same(water.BoundaryAngularImpulse(mount.pivot),{});
}
void pendulum()
{
    VesselGeometry g;
    HingeSettings h;
    h.damping=0;
    HingedVessel cup;
    ParticleLiquid water;
    ParticleSettings s;s.spacing=.01;
    check(water.Prepare(s) && cup.Start(g,h,.001),"small angle");
    // Independent check from the five disjoint slabs of the hollow shell.
    double volume=0,centre=0,inertia=0;
    const auto piece=[&](double x,double z,double w,double length,double height) {
        const double v=w*length*height;
        volume+=v;centre+=v*z;
        inertia+=v*((w*w+height*height)/12.+x*x+(z-.06)*(z-.06));
    };
    piece(0,.134,.116,.116,.008);
    for(double sign:{-1.,1.}) {
        piece(sign*.054,.065,.008,.116,.13);
        piece(0,.065,.10,.008,.13);
    }
    near(cup.Inertia(),g.dryMass*inertia/volume+h.extraInertia);
    near(cup.CentreDepth(),centre/volume);
    const double period=2*std::acos(-1.)*std::sqrt(cup.Inertia()/
        (9.81*g.dryMass*(cup.CentreDepth()-h.belowRim)));
    for (int i=0;i<2000;++i) {
        check(cup.Release(water,period/2000),"free swing");
        near(cup.Read().waterTorque,0);
    }
    near(cup.Read().angle,.001,1.e-8);
    near(cup.Read().speed,0.,1.e-7);
}
void feedback()
{
    HingeSettings h;
    HingedVessel cup;
    ParticleLiquid water;
    check(cup.Start({},h) && seed(cup.Boundary(),water,10,600),"fill");
    double total=0;
    for (int i=1;i<=240;++i) {
        const double u=std::min(1.,i/200.);
        check(cup.Drive(water,1./480.,20*rad*u*u*(3-2*u)),"lift");
        near(water.Volume(),.0006);
    }
    HingedVessel dry;
    ParticleLiquid air;
    check(dry.Start({},h,cup.Read().angle) && seed(dry.Boundary(),air,10,0),"dry");
    for (int i=0;i<180;++i) {
        const auto prev=cup.Read();
        check(cup.Release(water,1./480.) && dry.Release(air,1./480.),"drop");
        const auto& r=cup.Read();
        near(r.driveTorque,0.);
        near(r.angle,prev.angle+prev.speed/480.);
        near(cup.Inertia()*(r.speed-prev.speed),(r.waterTorque+r.weightTorque+r.bearingTorque)/480.);
        near(water.Volume(),.0006);
        total+=r.waterTorque/480.;
    }
    check(total<0 && cup.Read().angle<dry.Read().angle-.05,"load alters motion");
}
void reject()
{
    HingedVessel cup;
    HingeSettings h;
    ParticleLiquid water;
    check(!cup.Release(water,.002),"unconfigured");
    check(cup.Start({},h) && seed(cup.Boundary(),water,10,0),"configured");
    check(cup.Drive(water,.002,.001),"prescribed");
    const auto last=cup.Read();
    h.damping=-1;
    check(!cup.Start({},h),"negative damping");
    h.damping=0;h.belowRim=.5;
    check(!cup.Start({},h),"axle outside height");
    check(!cup.Drive(water,.002,.5) && !cup.Drive(water,.002,NAN) &&
          !cup.Release(water,0) && !cup.Release(water,.1),"invalid timestep or travel");
    near(water.Time(),.002);near(cup.Read().angle,last.angle);near(cup.Read().speed,last.speed);
    ParticleSettings s;s.spacing=.01;
    check(water.Reset(s,{{{.3,.3,.3},{20,0,0}}}),"fast sample");
    check(!cup.Release(water,.002),"solver rejects large motion");
    near(water.Time(),0.);near(cup.Read().angle,last.angle);near(cup.Read().speed,last.speed);
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Lip") lip();
    else if (name=="Impulse") impulse();
    else if (name=="Pendulum") pendulum();
    else if (name=="Feedback") feedback();
    else if (name=="Reject") reject();
    else return 2;
}
