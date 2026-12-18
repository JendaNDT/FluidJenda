#include "FluidJenda/BodyTank.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>
using namespace FluidJenda;
namespace {
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double a,double b,double tol=1.e-10)
{
    if (!(std::abs(a-b)<=tol)) {std::cerr<<a<<" expected "<<b<<'\n';std::exit(1);}
}
constexpr double dt=1./600;
void balance(const BodyTank& tank,double e0)
{
    const auto& r=tank.Read();
    near(r.totalJ+r.contactJ+r.viscousJ+r.bedLossJ,e0+r.driveWork,1.e-9);
    near(r.impulseError,0,1.e-9);
    near(r.level*.54-r.displaced,tank.WaterVolume(),1.e-12);
}
void passive()
{
    for (int detail:{1,2}) {
        TankSetup c;
        c.pool.modesX*=detail;c.pool.modesY*=detail;
        c.offset=0;
        BodyTank tank;
        require(tank.Start(c),"equilibrium");
        for (int n=0;n<600;++n) require(tank.Step(dt),"steady");
        near(tank.Read().displaced/(c.side*c.side*c.height),.5);
        near(tank.Read().verticalForce,9.81*tank.Mass());
        near(tank.Read().waveJ,0);
    }
    TankSetup s;
    BodyTank t;
    require(t.Start(s),"release");
    double prior=t.Read().totalJ,initial=prior;
    for (int i=0;i<36000;++i) {
        require(t.Step(dt),"passive");
        balance(t,initial);
        require(t.Read().totalJ<=prior+1.e-12,"energy growth");
        prior=t.Read().totalJ;
    }
    near(t.Read().time,60,1.e-8);
    require(t.Read().viscousJ>0 && t.Read().contactJ>0 && prior<initial,"loss");
    s.feedback=false;
    require(t.Start(s),"one way");
    for (int i=0;i<120;++i) require(t.Step(dt),"one way step");
    near(t.Read().waveJ,0);
}
void stone()
{
    for (int detail:{1,2}) {
        TankSetup s;s.sphere=true;s.offset=.045;s.damper=.30;
        s.pool.modesX*=detail;s.pool.modesY*=detail;
        BodyTank t;
        require(t.Start(s),"stone");
        const double initial=t.Read().totalJ;
        double bed=0;
        for (int i=0;i<600;++i) {
            require(t.Step(dt),"entry");
            balance(t,initial);
            require(t.Read().z>=s.radius && t.Read().bedImpulse>=0,"bed boundary");
            bed+=t.Read().bedImpulse;
        }
        const double rise=4*3.141592653589793*std::pow(s.radius,3)/3/.54;
        require(bed>0 && t.Read().resting && t.Read().waveJ>0,"settling");
        near(t.Read().level-s.pool.depth,rise,1.e-12);
        double level=0,prior=t.Read().level;
        for (int j=0;j<=200;++j) {
            require(BodyTank::SphereLevel(s,s.radius+.001*j,level),"extract");
            require(level<=prior+1.e-13,"capacity");prior=level;
        }
        near(level,s.pool.depth);
    }
}
void mirror()
{
    for (double depth:{.075,.12}) for (double speed:{0.,.30,.55}) {
        TankSetup s;s.offset=0;s.hull=true;s.y=.39;s.hullSpeed=speed;s.pool.depth=depth;
        BodyTank a,b;
        require(a.Start(s),"forward");
        s.hullX=.9-s.hullX;s.hullSpeed=-speed;
        require(b.Start(s),"reverse");
        const double initial=a.Read().totalJ;
        double peak=0;
        for (int i=0;i<1200;++i) {
            require(a.Step(dt,i<360) && b.Step(dt,i<360),"tow");
            balance(a,initial);balance(b,initial);
            near(a.Read().hullX,.9-b.Read().hullX);
            near(a.Read().dragX,-b.Read().dragX);
            near(a.Read().z,b.Read().z);
            WaveSample q,r;
            require(a.Waves().Sample(.31,.255,q) && b.Waves().Sample(.59,.255,r),"gauge");
            near(q.elevation,r.elevation);
            peak=std::max(peak,std::abs(q.elevation));
        }
        if (speed==0) near(peak,0);
        else require(peak>1.e-5 && a.Read().driveWork>0 && a.Read().hullSpeed<speed,"coast");
        require(!a.Step(dt,true),"drive stays off");
    }
}
void capacity()
{
    Flow g(10,4,.02);
    for (auto& c:g.cells) c.water.h=.1;
    for (int i=4;i<40;i+=10) g.cells[i].east=.15;
    const double initial=g.Volume();
    require(SetSubmergedBed(g,{{12,.04},{13,.04}},.12),"place");
    near(g.Volume(),initial);near(g.cells[0].water.h,.104);
    near(g.cells[12].water.h,.064);near(g.cells[15].water.h,.1,0);
    require(!SetSubmergedBed(g,{{13,.06}},.104) &&
            !SetSubmergedBed(g,{{13,.05},{15,.05}},.15) &&
            !SetSubmergedBed(g,{{13,.2}},.15),"capacity");
    near(g.cells[13].bed,.04,0);
    require(SetSubmergedBed(g,{{12,0},{13,0}},.15),"remove");
    near(g.Volume(),initial);
    for (const auto& c:g.cells) near(c.water.h,.1);
    g.cells[0].water.qx=.1;
    require(!SetSubmergedBed(g,{{13,.04}},.15),"not static");
}
void guards()
{
    TankSetup c;BodyTank t;
    require(t.Start(c) && t.Step(dt),"start");
    const auto prev=t.Read();
    require(!t.Step(NAN) && !t.Step(.1) && !t.Step(dt,true),"reject step");
    c.x=.001;require(!t.Start(c),"wall");
    c.x=.45;c.rim=.120001;require(!t.Start(c),"overflow");
    c.rim=.25;c.speed=INFINITY;require(!t.Start(c),"bad speed");
    near(t.Read().time,prev.time,0);near(t.Waves().EnergyJ(),prev.waveJ,0);
    c.sphere=true;c.speed=-50;
    require(t.Start(c) && !t.Step(dt),"tunnelling");
    near(t.Read().time,0);
    c={};c.hull=true;c.hullX=.8199;c.y=.45;
    require(t.Start(c) && !t.Step(dt,true),"end of rail");
    near(t.Read().hullX,c.hullX,0);
    c={};c.hull=true;c.y=.39;c.offset=0;c.hullSpeed=.70;c.resistance=1.1;c.pool.depth=.07;
    require(t.Start(c),"shallow");
    int n=0;while (n<350 && t.Step(dt,true)) ++n;
    require(n>0 && n<350 && !t.Step(dt,true),"linear bound");
    near(t.Read().time,n*dt);
}
void load()
{
    SurfaceWaves field;
    require(field.Reset({.9,.6,.12}),"field");
    FreeReading pose;pose.centre={.45,.3,.12};
    HullLoad r;
    require(SampleHull(field,.12,pose,{.1,.08,.04},1,r),"box");
    near(r.volume,.1*.08*.02);near(r.force.z,9.81*1000*r.volume);near(r.torque.SquaredLength(),0);
    pose.rotation=VesselRotation::Vector({.07,-.04,.02});
    pose.velocity={.2,.1,0};pose.omega={.1,.05,.2};
    require(SampleHull(field,.12,pose,{.1,.08,.04},1,r),"tilted");
    require(r.torque.x<0 && r.torque.y>0 && r.torque.z<0,"restoring");
    near((r.force+r.reaction).SquaredLength(),0);
    const auto p=pose.centre,f=r.force;
    const auto moment=Point3{p.y*f.z-p.z*f.y,p.z*f.x-p.x*f.z,p.x*f.y-p.y*f.x};
    near((moment+r.torque+r.reactionMoment).SquaredLength(),0,1.e-18);
    const auto old=r;
    pose.centre.x=-1;
    require(!SampleHull(field,.12,pose,{.1,.08,.04},1,r),"outside");
    near(r.volume,old.volume,0);
}
void replay()
{
    TankSetup s;s.hull=true;s.y=.4;s.offset=0;
    std::vector<double> reference;
    for (int fps:{30,60,120}) {
        BodyTank t;require(t.Start(s),"start");
        const double e0=t.Read().totalJ;
        std::vector<double> log;
        for (int j=0;j<fps;++j) {
            for (int i=0;i<600/fps;++i) {
                require(t.Step(dt,j<fps/2),"step");
                balance(t,e0);
                log.insert(log.end(),{t.Read().hullX,t.Read().z,t.Read().waveJ,t.Read().dragX});
            }
            if (j+1==fps/2) {
                BodyTank restored=t;
                for (int n=0;n<300;++n) {require(restored.Step(dt),"resume");balance(restored,e0);}
                log.push_back(restored.Read().waveJ);
            }
        }
        near(log[1200],t.Read().waveJ,0);
        if (reference.empty()) reference=log;
        require(log==reference,"frame grouping");
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view s=argv[1];
    if (s=="Passive") passive();
    else if (s=="Stone") stone();
    else if (s=="Mirror") mirror();
    else if (s=="Capacity") capacity();
    else if (s=="Guards") guards();
    else if (s=="Hull") load();
    else if (s=="Replay") replay();
    else return 1;
}
