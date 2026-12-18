#include "FluidJenda/FillSource.h"
#include "FluidJenda/SurfaceExchange.h"
#include "FluidJenda/VesselLoad.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
constexpr auto water=FluidMaterial::Water();
constexpr auto oil=FluidMaterial::Oil();
constexpr auto honey=FluidMaterial::Honey();

void require(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double actual,double expected,double tolerance=1.e-11)
{
    if (!(std::abs(actual-expected)<=tolerance)) {
        std::cerr<<actual<<" expected "<<expected<<'\n';std::exit(1);
    }
}
void properties()
{
    require(Flow(1,1,1.).Material()==water && ParticleSettings{}.material==water,"default liquid");
    near(water.MassKg(.001),1.);
    near(oil.MassKg(.001),.9);
    near(honey.MassKg(.001),1.42);
    near(water.HydrostaticPressurePa(2.4),23544.);
    near(oil.HydrostaticPressurePa(1.),8829.);
    near(honey.HydrostaticPressurePa(1.),13930.2);
    near(water.KinematicViscosityM2s(),1.e-6);
    require(!ParticleSettings{}.physicalViscosity,"legacy configuration");
    FluidMaterial custom;
    require(FluidMaterial::TryCustom(4,1200.,.6,custom),"custom");
    near(custom.KinematicViscosityM2s(),.0005);
    const auto saved=custom;
    const auto inf=std::numeric_limits<double>::infinity(),nan=std::numeric_limits<double>::quiet_NaN();
    for (double bad:{-1.,inf,nan}) {
        require(!FluidMaterial::TryCustom(4,bad,.1,custom),"invalid density");
        require(!FluidMaterial::TryCustom(4,900.,bad,custom),"invalid viscosity");
    }
    require(!FluidMaterial::TryCustom(4,0.,.1,custom) &&
            !FluidMaterial::TryCustom(3,900.,.1,custom) && custom==saved,"atomic validation");
    require(FluidMaterial::TryCustom(4,1200.,0.,custom) &&
            !FluidInteraction{custom,saved}.CanTransfer(),"same id, changed parameter");
    require(FluidMaterial::TryCustom(4,1000.,.001,custom) &&
            !FluidInteraction{custom,water}.CanTransfer(),"different id");
    for (const auto pair:{FluidInteraction{water,oil},FluidInteraction{oil,water}})
        require(!pair.CanTransfer() && pair.Relation()==FluidRelation::Immiscible,"oil pair");
    require(FluidInteraction{honey,water}.Relation()==FluidRelation::Soluble &&
            !FluidInteraction{water,honey}.CanTransfer(),"dissolution unavailable");
    Flow one(2,2,.1,custom),two(2,2,.1,water);
    InterfaceTransfer transfer;
    require(!one.StepCoupled(two,.001,transfer),"same density, distinct fluids");
    require(FluidInteraction{honey,oil}.Relation()==FluidRelation::Unspecified,"unknown pair");
}

void exchange()
{
    FluidMaterial custom;
    require(FluidMaterial::TryCustom(12,1072.,.025,custom),"custom fluid");
    for (auto f:{water,oil,honey,custom}) {
        Flow grid(2,2,.5,f);
        for (auto& cell:grid.cells) cell.water={.5,1.,-.25};
        const double initial=grid.MassKg(),mass=.001*f.DensityKgM3();
        ParticleSettings settings;
        settings.material=f;settings.spacing=.1;
        ParticleLiquid liquid;
        require(liquid.Prepare(settings),"empty target");
        SurfaceExchange bridge;
        ExchangeReceipt receipt;
        const std::vector<Point3> sites{{.2,.2,.4},{.7,.3,.4}};
        require(bridge.Take(grid,liquid,sites,receipt),"take two columns");
        near(receipt.volume,.002);near(receipt.massKg,2*mass);
        near(receipt.momentum.x,4*mass);near(receipt.momentum.y,-mass);
        near(liquid.MassKg(),receipt.massKg);near(grid.MassKg()+liquid.MassKg(),initial);
        Flow other(2,2,.5,f==oil?water:oil);
        for (auto& c:other.cells) c.water.h=.5;
        receipt={1.,{2.,3.,4.},5.};
        require(!bridge.Take(other,liquid,{{.3,.3,.2}},receipt) &&
                !bridge.Land(other,liquid,{0},receipt),"cross-material exchange");
        near(receipt.volume,1.);near(receipt.momentum.z,4.);near(receipt.massKg,5.);
        near(other.Volume(),.5);near(liquid.MassKg(),2*mass);
        require(bridge.Land(grid,liquid,{1,0},receipt),"land");
        near(receipt.massKg,2*mass);near(receipt.momentum.x,4*mass);
        near(receipt.momentum.y,-mass);near(liquid.MassKg(),0.);near(grid.MassKg(),initial);
        for (const auto& cell:grid.cells) {
            near(cell.water.h,.5);near(cell.water.qx,1.);near(cell.water.qy,-.25);
        }
        InterfaceTransfer t;t.forward=123.;
        require(!grid.StepCoupled(other,.001,t),"incompatible grids");
        near(grid.time,0.);near(other.time,0.);near(t.forward,123.);
        Flow east(2,2,.5,f);
        require(grid.StepCoupled(east,.001,t) && t.forward>0,"compatible grids");
        near(grid.MassKg()+east.MassKg(),initial);
    }
}

void immersion()
{
    std::cout<<"id,density_kg_m3,mu_Pa_s,time_s,bottom_m,surface_m,buoyancy_N,weight_N,drag_N,velocity_m_s\n"
             <<std::setprecision(12);
    for (auto f:{water,oil,honey}) {
        Flow g(2,2,.2,f);
        for (auto& c:g.cells) c.water.h=.2;
        VesselGeometry shape;
        shape.dryMass=.95;
        Immersion vessel;
        require(vessel.Attach(g,1,1,shape,.21),"attach");
        // Partial immersion. Allow for the rise of the surrounding liquid.
        const double bottom=.2-.001*(1./shape.Area()-1./.16);
        g.time=.01;
        require(vessel.Hold(g,bottom),"lower");
        const auto speed=vessel.Read().velocity;
        near(vessel.Read().drag,.5*f.DensityKgM3()*shape.drag*shape.Area()*speed*speed,1.e-9);
        g.time=.02;
        require(vessel.Hold(g,bottom),"stop");
        g.time=.03;
        require(vessel.Hold(g,bottom),"static reading");
        const auto r=vessel.Read();
        near(r.displaced,.001);near(r.inside,0.);
        const double expected=f==oil?-.4905:(f==water?.4905:4.6107);
        near(r.buoyancy-r.weight,expected);near(r.grip,-expected);
        // Save the actual release trajectory for the offline viewer.
        for (int tick=0;tick<=720;++tick) {
            if (tick) {
                require(g.Advance(.03+tick/240.) && vessel.Release(g),"release");
                if (tick==1) require(vessel.Read().velocity*expected>0,"release direction");
            }
            const auto& sample=vessel.Read();
            near(g.Volume(),.032);
            near(sample.inside,0.);
            near(sample.buoyancy,9.81*f.DensityKgM3()*sample.displaced);
            if (tick%4==0) {
                std::cout<<f.Id()<<','<<f.DensityKgM3()<<','<<f.DynamicViscosityPaS()<<','
                         <<tick/240.<<','<<sample.bottom<<','<<g.cells[0].bed+g.cells[0].water.h
                         <<','<<sample.buoyancy<<','<<sample.weight<<','<<sample.drag
                         <<','<<sample.velocity<<'\n';
            }
        }
        near(FlotationReserve(shape,.001,f),f.DensityKgM3()*(shape.Area()*shape.Height()-.001)-.95);
    }
}

void contents()
{
    Flow moving(2,2,.2,honey);
    for (auto& c:moving.cells) c.water={.2,.4,-.1};
    Immersion immersed;
    require(immersed.Attach(moving,1,1,{},.21),"above current");
    moving.time=.001;
    require(immersed.Hold(moving,.05) && immersed.Read().inside>0,"collect liquid");
    const double collected=1420.*immersed.Read().inside;
    near(immersed.Read().impulseX,2.*collected);
    near(immersed.Read().impulseY,-.5*collected);
    near(moving.MassKg()+collected,.032*1420.);

    Flow g(2,2,.2,oil),other(2,2,.2);
    Immersion v;
    VesselGeometry shape;
    require(v.Attach(g,1,1,shape,.3,.0005),"loaded");
    near(v.Read().mass,shape.dryMass+.45);
    other.time=.001;
    require(!v.Hold(other,.29),"changed material");
    near(v.Admit(.0005,water),0.);near(v.Admit(.0005,oil),.0005);
    near(v.Read().mass,shape.dryMass+.9);
    ParticleLiquid liquid;
    ParticleSettings s;s.spacing=.01;
    require(!v.ToParticles(g,liquid,s) && liquid.Prepare(s),"wrong settings");
    s.material=oil;
    require(!v.ToParticles(g,liquid,s),"prepared for water");
    near(v.Read().inside,.001);near(liquid.Volume(),0.);
    require(liquid.Prepare(s) && v.ToParticles(g,liquid,s),"matching handoff");
    near(liquid.MassKg(),.9);near(v.Read().mass,shape.dryMass);

    FloatingVessel body;
    const Point3 centre{.5,.5,.5};
    require(body.Start(shape,centre),"body");
    s.material=honey;
    require(liquid.Prepare(s),"honey target");
    FillSource source;
    require(source.Start(1.e-6,.001,water) && !source.Advance(liquid,body,.001),"wrong source");
    near(source.Pending(),0.);near(source.Remaining(),1.e-6);near(liquid.MassKg(),0.);
    require(source.Start(1.e-6,.001,honey) && source.Advance(liquid,body,.001),"honey source");
    near(source.Remaining(),0.);near(liquid.MassKg(),.00142);
    VesselLoad load;
    require(load.Begin(body,liquid),"load");
    const auto r=load.Read();
    near(r.massKg,shape.dryMass+.00142);
    near(r.combinedCentre.z,(centre.z*shape.dryMass+r.waterCentre.z*.00142)/r.massKg);
    s.material=water;
    require(liquid.Reset(s,liquid.Particles()) && !load.Sample(body,liquid),"reseed changed material");
    near(load.Read().massKg,r.massKg);
}

void impulse()
{
    struct Ceiling final : ParticleBoundary {
        bool Project(Point3& p,double radius) const override {
            if (p.z>.5-radius) p.z=.5-radius;
            return true;
        }
    } ceiling;
    struct Support final : ParticleBoundary {
        bool Project(Point3&,double) const override { return true; }
        WallSample SupportAt(Point3,double) const override { return {8.,{0,0,-20.}}; }
    } support;
    for (auto f:{water,oil,honey}) {
        ParticleLiquid liquid;
        ParticleSettings s;
        s.material=f;s.spacing=.1;s.gravity={};
        const Point3 p{.3,.4,.5-.048};
        require(liquid.Reset(s,{{p,{0,0,1.}}}) && liquid.Step(.001,&ceiling),"ceiling");
        const double momentum=f.DensityKgM3()*.001;
        near(liquid.Particles()[0].velocity.z,0.);
        near(liquid.BoundaryImpulse().z,momentum);
        near(liquid.UpwardImpulse(),momentum);
        near(liquid.BoundaryAngularImpulse({}).x,.4*momentum);
        near(liquid.BoundaryAngularImpulse({}).y,-.3*momentum);
        s.iterations=1;
        require(liquid.Reset(s,{{p,{}}}) && liquid.Step(.001,&support),"density support");
        const auto reaction=-momentum*liquid.Particles()[0].velocity.z;
        require(reaction>0,"nonzero pressure impulse");
        near(liquid.BoundaryDensityImpulse().z,reaction);
        near(liquid.UpwardDensityImpulse(),reaction);
        near(liquid.BoundaryImpulse().z,reaction);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view suite=argv[1];
    if (suite=="Properties") properties();
    else if (suite=="Exchange") exchange();
    else if (suite=="Immersion") immersion();
    else if (suite=="Contents") contents();
    else if (suite=="Impulse") impulse();
    else return 2;
}
