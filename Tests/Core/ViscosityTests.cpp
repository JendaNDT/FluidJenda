#include "FluidJenda/FreeVessel.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
void require(bool ok,const char* why)
{
    if (!ok) { std::cerr<<why<<'\n'; std::exit(1); }
}
void near(double a,double b,double tol=1.e-10)
{
    if (!(std::abs(a-b)<=tol)) { std::cerr<<a<<" expected "<<b<<'\n';std::exit(1); }
}
ParticleSettings config(FluidMaterial fluid)
{
    ParticleSettings s;
    s.material=fluid;s.spacing=.01;s.gravity={};s.physicalViscosity=true;
    s.smoothing=1; // must be ignored, even when mu is zero
    s.iterations=1;
    return s;
}
FluidMaterial custom(double rho,double mu)
{
    FluidMaterial f;
    require(FluidMaterial::TryCustom(10,rho,mu,f),"material");
    return f;
}

// At the centre of a regular stencil compare the initial decay rate to
// d/dt cos(kz) = -nu*k^2*cos(kz). Backtrace to land exactly on the stencil.
double shear(double d,FluidMaterial f)
{
    auto s=config(f);
    s.spacing=d;s.upper={.3,.3,.3};
    const double k=2.*std::acos(-1.)/.08,dt=.01*d*d/f.KinematicViscosityM2s();
    std::vector<LiquidParticle> cloud;
    for (int z=-1;z<=1;++z) for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) {
        const Point3 p{.1+x*d,.1+y*d,.1+z*d},v{std::cos(k*z*d),0,0};
        cloud.push_back({p-v*dt,v});
    }
    ParticleLiquid a;
    require(a.Reset(s,cloud) && a.Step(dt),"shear");
    const double rate=(1-a.Particles()[13].velocity.x)/dt;
    const double exact=f.KinematicViscosityM2s()*k*k;
    const double error=std::abs(rate/exact-1);
    std::cout<<d<<" m rate "<<rate<<" expected "<<exact<<" relative error "<<error<<'\n';
    return error;
}
void convergence()
{
    for (auto f:{custom(1000,10),custom(500,5),FluidMaterial::Honey()}) {
        const double a=shear(.01,f),b=shear(.005,f),c=shear(.0025,f);
        require(c<.0033 && b<.26*a && c<.26*b,"spatial convergence");
    }
}

struct Plate final : ParticleBoundary {
    ViscousWall surface{{0,0,1},{},.005};
    bool Project(Point3&,double) const override { return true; }
    ViscousWall ShearAt(Point3,double) const override { return surface; }
};
void wall()
{
    // At half-spacing the tangential wall mode has rate 2 nu/d^2.
    Plate plate;
    plate.surface.velocity={.04,0,0};
    const auto s=config(custom(1000,1));
    double previous=1;
    for (int steps:{10,20,40}) {
        ParticleLiquid a;
        require(a.Reset(s,{{{.1,.2,.005},{.14,0,0}}}),"plate");
        double momentum=0,angular=0;
        for (int i=0;i<steps;++i) {
            require(a.Step(.05/steps,&plate),"plate step");
            momentum+=a.BoundaryImpulse().x;
            angular+=a.BoundaryAngularImpulse({}).z;
        }
        const auto v=a.Particles()[0].velocity;
        near(v.z,0);near((.14-v.x)*a.MassKg(),momentum);near(-.2*momentum,angular);
        const double error=std::abs((v.x-.04)/.1-std::exp(-1.));
        std::cout<<steps<<" steps wall amplitude error "<<error<<'\n';
        require(error<previous*.52,"time convergence");
        previous=error;
    }
}
void conservation()
{
    for (auto f:{custom(900,0),FluidMaterial::Water(),FluidMaterial::Oil(),
                 FluidMaterial::Honey(),custom(1000,100)}) {
        const auto s=config(f);
        const double dt=.001;
        ParticleLiquid a;
        const Point3 v{.2,.1,0},w{-.1,.2,0};
        const Point3 p{.2,.2,.2},q{.21,.2,.2};
        require(a.Reset(s,{{p-v*dt,v},{q-w*dt,w}}) && a.Step(dt),"pair");
        const auto u=a.Particles()[0].velocity,b=a.Particles()[1].velocity;
        near(u.x+b.x,v.x+w.x);near(u.y,v.y);near(b.y,w.y);
        near(p.x*u.y-p.y*u.x+q.x*b.y-q.y*b.x,p.x*v.y-p.y*v.x+q.x*w.y-q.y*w.x);
        near(a.MassKg(),2.e-6*f.DensityKgM3());
        if (f.DynamicViscosityPaS()==0) near(u.x,v.x);
        else require(u.SquaredLength()+b.SquaredLength()<v.SquaredLength()+w.SquaredLength(),"energy");
    }
    ParticleLiquid a;
    require(a.Reset(config(FluidMaterial::Honey()),{{{.1,.1,.1},{.2,0,0}}}) && a.Step(.001),"free");
    near(a.Particles()[0].velocity.x,.2);
}
void vessel()
{
    const VesselGeometry g;
    const Point3 lip{.3,.3,.3},velocity{.35,0,.1};
    OpenVessel cup;
    require(cup.Set(g,lip,0),"cup");
    cup.SetMotion(lip,velocity,2.);
    const auto point=cup.World({0,0,.005-g.depth});
    const auto face=cup.ShearAt(point,.01);
    near(face.distance,.005);near(face.normal.z,1);
    near(face.velocity.x,.35-2.*(g.depth-.005));
    near(cup.ShearAt(cup.World({0,0,-g.Height()-.005}),.01).distance,.005);
    require(cup.ShearAt(lip,.01).distance>.04,"open rim");
    FreeVessel body;
    require(body.Start(g,lip,VesselRotation::Vector({0,.5,0}),velocity,{0,1,0}),"body");
    const auto base=body.World({0,0,.005-g.depth});
    const auto w=body.ShearAt(base,.01);
    near(w.normal.x,std::sin(.5));near(w.velocity.x,.35+base.z-lip.z);
    near(w.velocity.z,.1-base.x+lip.x);
    ParticleLiquid a;
    require(a.Reset(config(FluidMaterial::Honey()),{{point,{}}}) && a.Step(.001,&cup),"shear");
    // Purely tangential motion at the bottom, exact opposite x impulse.
    require(a.BoundaryImpulse().x<0,"nonzero shear reaction");
    near(a.BoundaryImpulse().x,-a.MassKg()*a.Particles()[0].velocity.x);
}
void rejection()
{
    ParticleLiquid a;
    Plate plate;
    require(a.Reset(config(custom(1000,2000)),{{{.1,.1,.005},{.2,0,0}}}),"init");
    require(a.Step(.000001,&plate),"initial step");
    const auto before=a.Particles()[0];
    const auto impulse=a.BoundaryImpulse();
    require(!a.Step(.01,&plate),"unbounded substeps");
    plate.surface.normal.x=std::numeric_limits<double>::quiet_NaN();
    require(!a.Step(.000001,&plate),"bad wall");
    near(a.Time(),.000001,0);
    near((before.position-a.Particles()[0].position).SquaredLength(),0,0);
    near((before.velocity-a.Particles()[0].velocity).SquaredLength(),0,0);
    near((impulse-a.BoundaryImpulse()).SquaredLength(),0,0);
    require(a.Step(.000001),"retry");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Shear") convergence();
    else if (name=="Wall") wall();
    else if (name=="Conservation") conservation();
    else if (name=="Vessel") vessel();
    else if (name=="Rejection") rejection();
    else return 2;
}
