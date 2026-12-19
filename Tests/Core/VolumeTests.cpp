#include "Volume3D/Tank.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace FluidJenda;
#define REQUIRE(expr) do { if (!(expr)) { std::cerr<<__LINE__<<": " #expr "\n"; std::exit(1); } } while (false)
void near(double a,double b,double tolerance=1e-11) { REQUIRE(std::abs(a-b)<=tolerance); }

VolumeConfig box(std::uint64_t id=1)
{
    VolumeConfig c;
    c.id=id;
    c.nx=2; c.ny=3; c.nz=4; c.dx=.25; c.depthM=.375;
    c.origin={double(id-1)*.5,-1,2};
    return c;
}

VolumeInputs timeline(const DomainWorld& world)
{
    return {world.AcquireSnapshot()->revision,VolumeMode::Timeline,{}};
}

void invalid()
{
    DomainWorld world;
    REQUIRE(world.Prepare(box()));
    auto inputs=timeline(world);
    inputs.markers={{.01,123,1}};
    VolumeTrial trial;
    REQUIRE(world.TryAdvance(.1,inputs,trial) && world.Commit(trial));
    const auto good=world.AcquireSnapshot();
    const auto bytes=world.LiveBytes();
    REQUIRE(world.Prepare(std::vector<VolumeRegion>{}).status==StepStatus::Invalid);
    auto reject=[&](VolumeConfig c) {
        const auto result=world.Prepare(c);
        REQUIRE(result.status==StepStatus::Invalid && result.region==c.id && *result.reason);
        REQUIRE(world.AcquireSnapshot()==good && world.LiveBytes()==bytes);
        REQUIRE(good->events.size()==1 && good->events[0].id==123);
    };
    for (int bad:{-1,0,std::numeric_limits<int>::max()}) {
        auto c=box(); c.nx=bad; reject(c);
        c=box(); c.ny=bad; reject(c);
        c=box(); c.nz=bad; reject(c);
    }
    const double inf=std::numeric_limits<double>::infinity();
    for (double bad:{-1.,inf,-inf,std::nan("")}) {
        auto c=box(); c.dx=bad; reject(c);
        c=box(); c.depthM=bad; reject(c);
        c=box(); c.gravity=bad; reject(c);
        c=box(); c.minDt=bad; reject(c);
        c=box(); c.maxDt=bad; reject(c);
        c=box(); c.cfl=bad; reject(c);
        if (!std::isfinite(bad)) { c=box(); c.origin.y=bad; reject(c); }
    }
    auto c=box(); c.id=0; reject(c);
    c=box(); c.nx=c.ny=c.nz=1000000000; reject(c);
    c=box(); c.nx=c.ny=1000000000; reject(c);
    c=box(); c.dx=0; reject(c);
    c=box(); c.dx=1e120; reject(c);
    c=box(); c.origin.x=1e30; reject(c);
    c=box(); c.cfl=.41; reject(c);
    c=box(); c.depthM=1.001; reject(c);
    c=box(); c.minDt=c.maxDt*2; reject(c);
}

void budget()
{
    struct Counter final : VolumeSeed {
        mutable int calls=0;
        VolumeCell Cell(int,int,int,VolumeCell cell) const override { ++calls; return cell; }
    } seed;
    auto c=box();
    VolumeBudget b;
    REQUIRE(MacGrid::Estimate(c,b));
    REQUIRE(b.bytes==24*sizeof(VolumeCell)+(36+32+30)*sizeof(VolumeFace));
    c.maxBytes=b.bytes-1;
    VolumeBudget estimate;
    REQUIRE(MacGrid::Estimate(c,estimate).status==StepStatus::OutOfBudget && estimate.bytes==b.bytes);
    DomainWorld world(b.bytes);
    REQUIRE(world.Prepare(c).status==StepStatus::OutOfBudget);
    REQUIRE(world.Prepare({{box(),&seed},{box(2)}}).status==StepStatus::OutOfBudget);
    REQUIRE(world.LiveBytes()==0 && seed.calls==0 && !world.AcquireSnapshot());
    c.maxBytes=b.bytes;
    REQUIRE(world.Prepare(c) && world.LiveBytes()==b.bytes);
    auto held=world.AcquireSnapshot();
    VolumeTrial trial;
    REQUIRE(world.TryAdvance(.1,timeline(world),trial));
    REQUIRE(world.LiveBytes()==b.bytes && world.Commit(trial));
    world.Reset();
    REQUIRE(world.LiveBytes()==b.bytes && !world.AcquireSnapshot());
    REQUIRE(world.Prepare(c).status==StepStatus::OutOfBudget);
    held.reset();
    REQUIRE(world.LiveBytes()==0 && world.Prepare(c));
    DomainWorld tiny(0);
    REQUIRE(tiny.Prepare(c).status==StepStatus::OutOfBudget);
    c=box(); c.nx=c.ny=50000;
    REQUIRE(world.Prepare(c).status==StepStatus::OutOfBudget && world.LiveBytes()==b.bytes);
}

void layout()
{
    DomainWorld world;
    auto c=box();
    REQUIRE(world.Prepare(c));
    const auto* g=world.AcquireSnapshot()->Find(1);
    REQUIRE(g && g->Budget().cells==24);
    REQUIRE(!g->Cell(-1,0,0) && !g->Cell(0,3,0) && !g->Cell(0,0,4));
    REQUIRE(g->Cell(1,2,3)==g->Cell(0,0,0)+23);
    for (int a=0;a<3;++a) {
        const MacAxis axis=static_cast<MacAxis>(a);
        const int x=2+(a==0),y=3+(a==1),z=4+(a==2);
        REQUIRE(g->Budget().faces[a]==std::size_t(x*y*z));
        const auto* first=g->Face(axis,0,0,0);
        REQUIRE(first && !g->Face(axis,x,0,0) && !g->Face(axis,0,y,0) && !g->Face(axis,0,0,z));
        for (int k=0;k<z;++k) for (int j=0;j<y;++j) for (int i=0;i<x;++i) {
            const auto* f=g->Face(axis,i,j,k);
            REQUIRE(f==first+(k*y+j)*x+i);
            const int pos[]={i,j,k},end[]={2,3,4};
            near(f->areaM2,pos[a]==0 || pos[a]==end[a] ? 0 : .0625);
            REQUIRE(f->speed==0 && f->wallSpeed==0);
        }
    }
    REQUIRE(!g->Face(static_cast<MacAxis>(-1),0,0,0));
    near(g->Cell(0,0,0)->alpha,1); near(g->Cell(0,0,1)->alpha,.5); near(g->Cell(0,0,2)->alpha,0);
    near(g->VolumeM3(),.5*.75*.375);
    c.material=FluidMaterial::Oil();
    c.depthM=1;
    REQUIRE(world.Prepare(c));
    near(world.AcquireSnapshot()->Find(1)->MassKg(),337.5);
    c.nx=c.ny=c.nz=1; c.gravity=c.depthM=0;
    REQUIRE(world.Prepare(c));
    near(world.AcquireSnapshot()->Find(1)->MassKg(),0);
}

struct Mask final : VolumeSeed {
    int failure=0;
    VolumeCell Cell(int i,int j,int k,VolumeCell c) const override
    {
        if (failure==1 || (!failure && i==0 && j==0 && k==0)) return {0,0,0};
        if (i==1 && j==2 && k==1) {
            c.beta=.25; c.pressurePa=120;
            if (failure==2) c.beta=-.1;
            if (failure==3) c.alpha=1.01;
            if (failure==4) c.pressurePa=NAN;
            if (failure==5) c.beta=0;
        }
        return c;
    }
    VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace f) const override
    {
        if (i==1 && j==1 && k==1) {
            f.speed=a==MacAxis::X ? 2 : (a==MacAxis::Y ? -4 : 6);
            f.areaM2*=.5;
            if (failure==6) f.speed=NAN;
            if (failure==7) f.areaM2=.07;
            if (failure==8) f.wallSpeed=INFINITY;
        }
        if (i==0 && a==MacAxis::X) {
            if (failure==9) f.areaM2=.01;
            if (failure==10) f.speed=1;
        }
        return f;
    }
};

void masks()
{
    DomainWorld world;
    Mask mask;
    REQUIRE(world.Prepare({{box(),&mask}}));
    const auto before=world.AcquireSnapshot();
    const auto* grid=before->Find(1);
    near(grid->VolumeM3(),(9.-1.-.5*.75)/64.);
    near(grid->MassKg(),119.140625);
    near(grid->Face(MacAxis::X,1,0,0)->areaM2,0);
    near(grid->Face(MacAxis::Z,1,1,1)->areaM2,.03125);
    near(grid->StepLimit(),.1/12);
    const auto bytes=world.LiveBytes();
    for (int n=1;n<=10;++n) {
        mask.failure=n;
        auto r=world.Prepare({{box()},{box(2),&mask}});
        REQUIRE(r.status==StepStatus::Invalid && r.region==2);
        if (n>=2 && n<=5) REQUIRE(r.index==11);
        REQUIRE(world.AcquireSnapshot()==before && world.LiveBytes()==bytes);
    }
}

void probes()
{
    DomainWorld world;
    auto b=box(2); b.depthM=0;
    Mask mask;
    REQUIRE(world.Prepare({{b},{box(),&mask}}));
    const auto state=world.AcquireSnapshot();
    REQUIRE(state->grids.front()->Config().id==1 && !state->Find(3));
    VolumeProbe p;
    REQUIRE(state->Probe({.25,-.75,2.25},p));
    REQUIRE(p.i==1 && p.j==1 && p.k==1 && p.region==1 && p.revision==state->revision);
    near(p.centre.x,.375); near(p.centre.y,-.625); near(p.centre.z,2.375);
    near(p.velocity.x,1); near(p.velocity.y,-2); near(p.velocity.z,3);
    REQUIRE(state->Probe({.25,-.5,2.25},p));
    near(p.cell.alpha,.5); near(p.cell.beta,.25); near(p.cell.pressurePa,120);
    REQUIRE(state->Probe({0,-1,2},p) && p.cell.beta==0);
    REQUIRE(state->Probe({std::nextafter(.5,0.),-1,2},p) && p.region==1);
    REQUIRE(state->Probe({.5,-1,2},p) && p.region==2 && !p.cell.alpha);
    REQUIRE(!state->Probe({1,-1,2},p) && !state->Probe({.5,-.25,2},p));
    REQUIRE(!state->Probe({.5,-1,3},p) && !state->Probe({NAN,-1,2},p) && p.region==2);
    b.origin.x=std::nextafter(.5,0.);
    REQUIRE(world.Prepare({{box()},{b}}).status==StepStatus::Conflict);
    b.origin.x=10; b.id=1;
    REQUIRE(world.Prepare({{box()},{b}}).status==StepStatus::Conflict);
    REQUIRE(world.AcquireSnapshot()==state);
}

void schedule()
{
    DomainWorld world;
    Mask mask;
    REQUIRE(world.Prepare({{box()},{box(2),&mask}}));
    auto inputs=timeline(world);
    inputs.markers={{.017,3,1},{.01,2,2},{.01,1,1},{.03,4,2}};
    VolumeTrial trial;
    const auto r=world.TryAdvance(.03,inputs,trial);
    REQUIRE(r && r.region==2);
    near(r.recommendedDt,.1/12);
    const auto& ends=trial.Ends();
    REQUIRE(ends.size()==5 && ends[1]==.01 && ends[2]==.017 && ends.back()==.03);
    double t=0;
    for (double end:ends) { REQUIRE(t<end && end-t<=r.recommendedDt); t=end; }
    REQUIRE(world.AcquireSnapshot()->events.empty());
    REQUIRE(world.Commit(trial));
    const auto state=world.AcquireSnapshot();
    REQUIRE(state->time==.03 && state->events.size()==4);
    for (int i=0;i<4;++i) REQUIRE(state->events[i].id==i+1);
    REQUIRE(world.TryAdvance(.04,inputs,trial).status==StepStatus::Conflict);
    inputs=timeline(world);
    for (double bad:{.03,-1.,std::nan(""),std::numeric_limits<double>::infinity()})
        REQUIRE(world.TryAdvance(bad,inputs,trial).status==StepStatus::Invalid);
    REQUIRE(world.TryAdvance(1e30,inputs,trial).status==StepStatus::OutOfBudget);
    inputs.mode=VolumeMode::Dynamics;
    REQUIRE(world.TryAdvance(.04,inputs,trial).status==StepStatus::Unsupported);
    inputs.mode=VolumeMode::Timeline;
    for (auto m:std::vector<VolumeMarker>{{.03,1,1},{.05,1,1},{NAN,1,1},{.04,0,1},{.04,3,5}}) {
        inputs.markers={m};
        REQUIRE(world.TryAdvance(.04,inputs,trial).status==StepStatus::Invalid);
    }
    inputs.markers={{.035,3,1},{.035,3,2}};
    REQUIRE(world.TryAdvance(.04,inputs,trial).status==StepStatus::Conflict);
    inputs.markers={{.03+1e-12,5,1}};
    REQUIRE(world.TryAdvance(.04,inputs,trial).status==StepStatus::RetrySmallerDt);
    REQUIRE(world.AcquireSnapshot()==state && !world.Commit(trial));
    auto c=box();
    c.maxDt=1;
    REQUIRE(world.Prepare(c));
    near(world.AcquireSnapshot()->Find(1)->StepLimit(),std::sqrt(.1/9.81));
    c.gravity=0;
    REQUIRE(FluidMaterial::TryCustom(4,1000,100,c.material) && world.Prepare(c));
    near(world.AcquireSnapshot()->Find(1)->StepLimit(),.0625/.6);
    c.minDt=.5;
    REQUIRE(world.Prepare(c));
    REQUIRE(world.TryAdvance(1,timeline(world),trial).status==StepStatus::RetrySmallerDt);
    c=box();
    c.minDt=c.maxDt=.01;
    REQUIRE(world.Prepare(c));
    for (int step=1;step<=1000;++step) {
        REQUIRE(world.TryAdvance(step*.01,timeline(world),trial));
        REQUIRE(trial.Ends().size()==1 && trial.Ends().back()==step*.01);
        REQUIRE(world.Commit(trial));
    }
}

void transaction()
{
    struct Nested final : VolumeSeed {
        DomainWorld* target=nullptr;
        mutable bool tried=false;
        VolumeCell Cell(int,int,int,VolumeCell cell) const override
        {
            if (!tried) {
                tried=true;
                REQUIRE(target->Prepare(box(3)).status==StepStatus::Conflict);
                REQUIRE(target->Reset().status==StepStatus::Conflict);
                return {1,0,0};
            }
            return cell;
        }
    } nested;
    VolumeSnapshot retained;
    {
        DomainWorld world,foreign;
        REQUIRE(world.Prepare({{box()},{box(2)}}) && foreign.Prepare(box()));
        auto inputs=timeline(world);
        inputs.markers={{.02,1,1},{.02,2,2}};
        const auto initial=world.AcquireSnapshot();
        nested.target=&world;
        REQUIRE(!world.Prepare({{box(),&nested}}) && nested.tried && world.AcquireSnapshot()==initial);
        VolumeTrial first,second;
        REQUIRE(world.TryAdvance(.02,inputs,first));
        REQUIRE(foreign.Commit(first).status==StepStatus::Conflict);
        REQUIRE(world.TryAdvance(.03,inputs,second));
        first.Discard();
        REQUIRE(!world.Commit(first) && world.AcquireSnapshot()==initial);
        REQUIRE(world.TryAdvance(.02,inputs,first) && world.Commit(first));
        retained=world.AcquireSnapshot();
        REQUIRE(!world.Commit(first) && !world.Commit(second));
        REQUIRE(retained->events.size()==2 && initial->events.empty());
        VolumeProbe p;
        for (auto id:{1,2}) {
            REQUIRE(retained->Probe(box(id).origin,p) && p.time==.02 && p.revision==retained->revision);
            REQUIRE(initial->Probe(box(id).origin,p) && p.time==0 && p.revision==initial->revision);
        }
        REQUIRE(world.TryAdvance(.04,timeline(world),second));
        world.Reset();
        REQUIRE(!world.Commit(second) && !world.AcquireSnapshot());
        REQUIRE(world.Prepare(box()) && !world.Commit(second));
        REQUIRE(world.AcquireSnapshot()->revision>retained->revision);
        REQUIRE(world.TryAdvance(.04,timeline(world),second));
        REQUIRE(!world.TryAdvance(0,timeline(world),second) && !world.Commit(second));
    }
    VolumeProbe p;
    REQUIRE(retained->Probe(box(2).origin,p) && p.time==.02 && p.region==2);
}

void hydrostatic()
{
    for (int n:{20,40,80}) {
        VolumeLab::Tank tank(n);
        DomainWorld world;
        REQUIRE(tank.Prepare(world));
        const auto state=world.AcquireSnapshot();
        const auto* grid=state->Find(1);
        near(grid->VolumeM3(),.5); near(grid->MassKg(),500);
        double worst=0;
        for (int k=0;k<n;++k) for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto* cell=grid->Cell(i,j,k);
            REQUIRE(cell && cell->beta==1 && cell->alpha==(k<n/2 ? 1 : 0));
            const double expected=std::max(0.,4905.-9810.*(k+.5)/n);
            worst=std::max(worst,std::abs(cell->pressurePa-expected));
        }
        const double wall=1.5*grid->Cell(0,0,0)->pressurePa-.5*grid->Cell(0,0,1)->pressurePa;
        std::cout<<"N="<<n<<" bytes="<<world.LiveBytes()<<" maxAbsPa="<<worst<<" wallPa="<<wall<<"\n";
        REQUIRE(worst<1e-10);
        near(wall,4905.);
        VolumeTrial trial;
        REQUIRE(world.TryAdvance(60,timeline(world),trial));
        REQUIRE(trial.Ends().back()==60 && world.Commit(trial));
        REQUIRE(world.AcquireSnapshot()->Find(1)==grid);
    }
}

void sweep()
{
    DomainWorld world;
    double worst=0;
    for (int n=1;n<=512;++n) {
        auto c=box();
        c.nx=n%9+1; c.ny=n%11+1; c.nz=n%17+1;
        c.dx=1./(1+n%13);
        c.depthM=c.nz*c.dx*(n%33/32.);
        c.origin={-123.25,2000.75,-.3};
        REQUIRE(world.Prepare(c));
        const auto snapshot=world.AcquireSnapshot();
        const auto* grid=snapshot->Find(1);
        const double expected=1000.*c.nx*c.ny*c.dx*c.dx*c.depthM;
        worst=std::max(worst,std::abs(grid->MassKg()-expected));
        VolumeProbe p;
        for (int k=0;k<c.nz;++k) {
            REQUIRE(snapshot->Probe(c.origin+Point3{.5,.5,k+.5}*c.dx,p));
            REQUIRE(p.i==0 && p.j==0 && p.k==k && p.cell.alpha>=0 && p.cell.alpha<=1);
        }
        VolumeTrial trial;
        for (int step=1;step<=20;++step) {
            REQUIRE(world.TryAdvance(step*.043,timeline(world),trial) && world.Commit(trial));
            REQUIRE(world.LiveBytes()==grid->Budget().bytes);
        }
    }
    std::cout<<"512 boxes, maxAbsKg="<<worst<<"\n";
    REQUIRE(worst<1e-9);
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view suite=argv[1];
    if (suite=="Invalid") invalid();
    else if (suite=="Budget") budget();
    else if (suite=="Layout") layout();
    else if (suite=="Masks") masks();
    else if (suite=="Probes") probes();
    else if (suite=="Schedule") schedule();
    else if (suite=="Transaction") transaction();
    else if (suite=="Hydrostatic") hydrostatic();
    else if (suite=="Sweep") sweep();
    else return 2;
    return 0;
}
