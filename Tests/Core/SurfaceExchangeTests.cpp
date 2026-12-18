#include "Carry.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double a,double b,double tol=1.e-12)
{
    if (!(std::abs(a-b)<=tol)) {
        std::cerr<<"expected "<<b<<", got "<<a<<'\n';std::exit(1);
    }
}

ParticleSettings settings() {
    ParticleSettings s;
    s.spacing=.01;
    s.gravity={};
    return s;
}

struct Tank {
    Flow grid{90,60,.01};
    SurfaceWaves waves;
    SurfaceExchange transfer;
    ParticleLiquid liquid;
    ImpactReport result;
    Tank() {
        for (auto& c:grid.cells) c.water.h=.12;
        require(waves.Reset({.9,.6,.12}),"pool");
        require(liquid.Reset(settings(),{{{.275,.305,.123},{.3,-.4,-2}},
                                         {{.625,.305,.123},{0,0,-2}},
                                         {{.40,.305,.123},{0,0,0}}}),"drops");
    }
    bool land(std::vector<std::size_t> ids,double efficiency=.25) {
        return transfer.LandWaves(grid,liquid,ids,waves,result,efficiency);
    }
};
void impacts()
{
    Tank t;
    require(t.land({1,0}),"simultaneous");
    const auto& r=t.result;
    require(r.events.size()==2 && r.events[0].particle==0 && r.events[1].particle==1,"canonical order");
    near(t.grid.Volume(),.064802);
    near(t.liquid.Volume(),.000001);
    near(t.liquid.Particles()[0].position.x,.40);
    near(r.receipt.momentum.z,-.004);
    near(r.receipt.momentum.x,.0003);
    near(r.receipt.momentum.y,-.0004);
    near(r.gridDeltaJ,.5*1000*.54*9.81*r.rise*r.rise+.5*(.0003*.0003+.0004*.0004)/(.1*(.12+r.rise)));
    const auto& a=t.grid.cells[r.events[0].cell].water;
    near(a.qx*.1,.0003);near(a.qy*.1,-.0004);
    near(r.supportMoment.x-.5*a.h*.1*a.qy,.305*(-.004)+.123*.0004);
    near(r.supportMoment.y+.5*a.h*.1*a.qx,.123*.0003+.9*.002);
    near(r.supportMoment.z,0);
    for (const auto& c:t.grid.cells) near(c.water.h,.12+.000002/.54);
    for (const auto& e:r.events) {
        PoolReading read;
        require(t.transfer.ReadPool(t.grid,t.waves,e.position,read) && read.wave.verticalSpeed<0,"two centres");
        near(read.Height(),.12+r.rise);
    }
    Tank u;
    require(u.land({0,1}),"in order");
    near(u.waves.EnergyJ(),t.waves.EnergyJ(),0);
    Tank still;
    require(still.land({2}),"zero");
    near(still.waves.EnergyJ(),0);
    near(still.result.rise,1.e-6/.54);
    Tank local;
    ExchangeReceipt receipt;
    require(local.transfer.Land(local.grid,local.liquid,{1},receipt),"v23");
    near(local.grid.Volume(),.064801);
    near(local.grid.cells[30*90+62].water.h,.13);
}

void impactBudget()
{
    Tank t;
    require(t.waves.Impact(.275,.305,.02,.001),"previous pulse");
    const double before=t.waves.EnergyJ();
    require(t.land({0,1},1.e-6),"limited");
    const auto& r=t.result;
    require(r.gain>0 && r.gain<1 && r.waveDeltaJ<=r.budgetJ && r.waveDeltaJ>.999*r.budgetJ,"bound");
    near(t.waves.EnergyJ()-before,r.waveDeltaJ);
    require(r.events[0].approach<2,"moving surface");
    const auto start=t.waves.EnergyJ();
    for (int i=0;i<600;++i) {
        require(t.waves.Advance(.1),"decay");
        require(t.waves.EnergyJ()<=start+1.e-12,"passive");
    }
    near(t.waves.Time(),60,1.e-9);
    near(t.grid.MassKg()+1000*t.liquid.Volume(),64.803,1.e-9);
}

void impactGuards()
{
    Tank t;
    t.result.time=99;
    require(!t.land({}) && !t.land({0,0}) && !t.land({0,3}) && !t.land({1},NAN),"invalid");
    require(t.waves.Advance(.001) && !t.land({1}),"clock");
    near(t.result.time,99);near(t.grid.Volume(),.0648);near(t.liquid.Volume(),3.e-6);
    for (const auto reason:{PoolStatus::Dry,PoolStatus::Boundary,PoolStatus::Bed,PoolStatus::Depth,
                            PoolStatus::Amplitude,PoolStatus::Geometry}) {
        Tank u;
        if (reason==PoolStatus::Dry) u.grid.cells[10].water.h=0;
        if (reason==PoolStatus::Boundary) {
            for (int j=0;j<60;++j) u.grid.cells[j*90+40].east=1;
            u.grid.cells[50].water.h=0;
        }
        if (reason==PoolStatus::Bed) u.grid.cells[10].bed=.01;
        if (reason==PoolStatus::Depth) u.grid.cells[10].water.h=.04;
        if (reason==PoolStatus::Amplitude) require(u.waves.AddMode(1,0,.01,0),"large");
        if (reason==PoolStatus::Geometry) require(u.waves.Reset({}),"other");
        require(u.land({0}) && u.result.status==reason && !u.waves.Ready(),"fallback");
        if (reason==PoolStatus::Boundary) near(u.grid.cells[50].water.h,0);
    }
    Tank dry;
    dry.grid.cells[10].water.h=0;
    require(dry.waves.AddMode(1,0,.001,0),"wave before wall");
    PoolReading dryReading;
    require(dry.transfer.ReadPool(dry.grid,dry.waves,{.105,.005,0},dryReading) &&
            dryReading.status==PoolStatus::Dry && dryReading.Height()==0,"no displaced dry surface");
    Tank mismatch;
    WavePool oil{.9,.6,.12};
    oil.fluid=FluidMaterial::Oil();
    require(mismatch.waves.Reset(oil) && !mismatch.land({0}),"material");
    near(mismatch.liquid.Volume(),3.e-6);
    Tank crest;
    require(crest.waves.AddMode(0,2,-.002,0),"crest");
    require(crest.liquid.Reset(settings(),{{{.275,.305,.126},{0,0,-1}}}),"above base");
    require(crest.land({0}) && !crest.land({0}),"once on crest");
    Tank trough;
    require(trough.waves.AddMode(0,2,.002,0),"trough");
    require(!trough.land({0}),"still airborne");
}

void roundTrip()
{
    Flow g(2,1,.1);
    g.cells[0].water={.1,.02,-.01};
    g.cells[1].water={.05,-.015,.01};
    SurfaceExchange transfer({.3,.3,.2});
    ParticleLiquid l;
    ExchangeReceipt batch;
    require(l.Prepare(settings()),"prepare");
    const auto v=g.Volume();
    const Point3 p{.35,.35,.29},q{.45,.35,.24},r{.37,.35,.29};
    require(transfer.Take(g,l,{p,q},batch),"take two columns");
    near(batch.volume,2.e-6);
    near(batch.momentum.x,-.0001);
    near(batch.momentum.y,.0001);
    near(g.cells[0].water.h,.0999);
    near(g.cells[1].water.h,.0499);
    near(g.cells[0].water.qx/g.cells[0].water.h,.2);
    near(l.Particles()[1].velocity.y,.2);
    require(transfer.Take(g,l,{r},batch),"add to moving liquid");
    near(l.Volume()+g.Volume(),v);
    require(transfer.Land(g,l,{2,0},batch),"unordered subset");
    near(l.Particles().front().position.x,q.x);
    require(transfer.Land(g,l,{0},batch),"last drop");
    near(l.Volume(),0);
    near(g.Volume(),v);
    near(g.cells[0].water.qx,.02);
    near(g.cells[1].water.qy,.01);
    near(g.added,0);near(g.lost,0);
    require(l.Step(.001) && g.Advance(.001),"aligned empty step");
    require(transfer.Take(g,l,{p},batch),"refill");
    near(l.Time(),.001);
    require(l.Step(.001),"step after refill");
}

void landing()
{
    Flow g(2,1,.1);
    g.cells[1].water={.05,.02,-.01};
    ParticleLiquid l;
    SurfaceExchange transfer;
    ExchangeReceipt batch;
    auto s=settings();s.lower.z=-.02;
    require(l.Reset(s,{{{.05,.05,.01},{.4,-.3,-1.}},
                       {{.15,.05,.053},{-.1,.5,-2.}}}),"prepare drops");
    require(!transfer.Land(g,l,{1,0},batch),"high drop");
    near(g.cells[1].water.h,.05);
    for (int i=0;i<3;++i) require(l.Step(.002) && g.Advance(l.Time()),"fall");
    // Make the first cell dry again after the grid's own advection.
    g.cells[0].water={};
    g.cells[1].water={.05,.02,-.01};
    const auto v=g.Volume()+l.Volume();
    require(transfer.Land(g,l,{0,1},batch),"two impacts");
    near(batch.momentum.x,.0003);near(batch.momentum.y,.0002);near(batch.momentum.z,-.003);
    near(g.cells[0].water.h,.0001);
    near(g.cells[0].water.qx,.00004);
    near(g.cells[1].water.qx,.01999);
    near(g.cells[1].water.qy,-.00995);
    near(g.Volume(),v);
    require(l.Particles().empty(),"remove deposited samples");
}

void guards()
{
    ParticleLiquid l;
    auto s=settings();
    require(l.Prepare(s),"prepare");
    Flow g(3,1,.1);
    g.cells[0].water={.1,.02,0};
    g.cells[1].water={.00015,0,0};
    g.cells[2].solid=true;
    SurfaceExchange transfer;
    ExchangeReceipt batch{1.,{2,3,4}};
    const auto v=g.Volume();
    const Point3 p{.05,.05,.09},q{.15,.05,.0001},r{.17,.05,.0001};
    // A raised bottom puts even the shallow samples inside the particle domain.
    g.cells[1].bed=.1;
    require(!transfer.Take(g,l,{p,q+Point3{0,0,.1},r+Point3{0,0,.1}},batch),"insufficient stock");
    require(!transfer.Take(g,l,{p,{.25,.04,.05}},batch),"solid");
    require(!transfer.Take(g,l,{p,p},batch),"duplicate");
    require(!transfer.Take(g,l,{{.05,.05,.5}},batch),"out of water");
    require(!transfer.Take(g,l,{{std::numeric_limits<double>::quiet_NaN(),.1,.1}},batch),"NaN site");
    require(!transfer.Take(g,l,{{-.01,.1,.1}},batch),"outside");
    near(g.Volume(),v);near(batch.volume,1);near(batch.momentum.z,4);
    require(l.Particles().empty(),"partial withdrawal");
    require(transfer.Take(g,l,{p,{.07,.05,.09}},batch),"valid");
    const double h=g.cells[0].water.h;
    require(!transfer.Take(g,l,{p},batch),"overlap with existing");
    require(!transfer.Land(g,l,{1,1},batch),"repeat");
    require(!transfer.Land(g,l,{1,2},batch),"index");
    near(g.cells[0].water.h,h);
    near(batch.volume,2.e-6);
    require(l.Step(.001),"post-rejection step");
    require(!transfer.Land(g,l,{1},batch),"clock mismatch");
    require(l.Particles().size()==2,"lost after rejection");
    near(g.Volume()+l.Volume(),v);
    near(l.Time(),.001);
}

void quantum()
{
    ParticleLiquid l;
    require(l.Prepare(settings()),"prepare");
    Flow g(1,1,.1);
    SurfaceExchange transfer;
    ExchangeReceipt batch;
    const Point3 p{.05,.05,.10005};
    g.cells[0].bed=.1;
    g.cells[0].water={.00015,.00003,0};
    require(transfer.Take(g,l,{p},batch),"single quantum");
    near(g.cells[0].water.h,.00005);
    require(!transfer.Take(g,l,{{.07,.05,.10001}},batch),"sub-quantum");
    near(g.cells[0].water.h,.00005);
    require(transfer.Land(g,l,{0},batch),"return quantum");
    g.cells[0].water={.0001,.00002,0};
    require(transfer.Take(g,l,{p},batch),"exact exhaustion");
    near(g.cells[0].water.h,0,0);
    near(g.cells[0].water.qx,0,0);
    require(transfer.Land(g,l,{0},batch),"dry return");
    near(g.cells[0].water.qx,.00002);
}

void carry(bool complete,FluidMaterial material={})
{
    Carry::Demo d(material);
    require(d.Reset(5) && d.Scoop(),"scoop");
    require(!d.Scoop(),"double scoop");
    near(d.initial,.0147);near(d.loaded,.0005);near(d.taken.x,material.MassKg(.0005)*.04);
    near(d.liquid.MassKg(),material.MassKg(.0005));
    near(d.Measure().left,.0107);
    double air=0;
    for (int i=1;i<=4*Carry::Hz;++i) {
        require(d.Step(complete?120:90),"carry step");
        const auto m=d.Measure();
        if (i<=2*Carry::Hz) near(m.inCup,.0005);
        near(m.Total(),d.initial);
        near(d.liquid.MassKg()+d.grid.MassKg(),material.MassKg(d.initial),1.e-9);
        near(d.liquid.Time(),d.grid.time,1.e-9);
        near(m.right-.0035,d.dropped);
        air=std::max(air,m.air);
    }
    require(d.maxVolumeError<1.e-12 && d.maxImpulseError<1.e-10 && air>0,"audit");
    require(d.landed.z<0,"downward impact");
    if (complete) {
        near(d.Measure().right,.004);
        require(d.liquid.Particles().empty(),"did not empty");
    } else {
        require(d.Measure().inCup>0 && d.dropped>0,"not a partial pour");
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view name=argv[1];
    if (name=="RoundTrip") roundTrip();
    else if (name=="Landing") landing();
    else if (name=="Guards") guards();
    else if (name=="Quantum") quantum();
    else if (name=="Carry") carry(true);
    else if (name=="OilCarry") carry(true,FluidMaterial::Oil());
    else if (name=="HoneyCarry") carry(true,FluidMaterial::Honey());
    else if (name=="Partial") carry(false);
    else if (name=="Impact") impacts();
    else if (name=="ImpactBudget") impactBudget();
    else if (name=="ImpactGuards") impactGuards();
    else return 1;
}
