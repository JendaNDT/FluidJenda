#include "FluidJenda/Volume3D.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;
#define REQUIRE(expr) do { if (!(expr)) { std::cerr<<__LINE__<<": " #expr "\n"; std::exit(1); } } while (false)
void near(double a,double b,double tolerance=1e-10)
{
    REQUIRE(std::abs(a-b)<=tolerance);
}

VolumeConfig box(int n)
{
    VolumeConfig c;
    c.id=1; c.dx=1./n;
    c.nx=c.ny=c.nz=n;
    c.depthM=1; c.gravity=0;
    return c;
}

VolumeInputs inputs(const DomainWorld& world)
{
    VolumeInputs in;
    in.revision=world.AcquireSnapshot()->revision;
    return in;
}

VolumeSnapshot advance(DomainWorld& world,double end,const VolumeInputs& in)
{
    const auto old=world.AcquireSnapshot();
    VolumeTrial trial;
    const auto result=world.TryAdvance(end,in,trial);
    if (!result) std::cerr<<result.reason<<" idx="<<result.index<<" residual="<<result.residual<<"\n";
    REQUIRE(result && result.residual<=1e-7 && world.AcquireSnapshot()==old);
    REQUIRE(world.Commit(trial) && !world.Commit(trial));
    const auto state=world.AcquireSnapshot();
    REQUIRE(state->time==end && state->revision==old->revision+1);
    for (const auto& g:state->grids) {
        REQUIRE(g->Projection().maxDivergenceDt<=1e-5 && g->Projection().residual<=1e-7);
        REQUIRE(g.get()!=old->Find(g->Config().id));
        REQUIRE(g->MassKg()==old->Find(g->Config().id)->MassKg());
    }
    return state;
}

// Two separated sealed cavities. The manufactured velocity is the sum of
// an exact pressure gradient and a divergence-free circulation on four faces.
// The pressure has zero mean in each cavity and jumps across the separator.
struct Cavities final : VolumeSeed {
    int n;
    double dt;
    Cavities(int size,double seconds):n(size),dt(seconds) {}
    double exact(int i,int j,int k) const
    {
        const double x=((i%(n/2))+.5)/n-.25, y=(j+.5)/n-.5,z=(k+.5)/n-.5;
        return (i<n/2 ? 3. : -2.)*(12*x+7*y+5*z+2*x*y-4*y*z);
    }
    double loop(MacAxis a,int i,int j) const
    {
        if (a==MacAxis::X && i==1 && j<2) return j==0 ? .03125 : -.03125;
        if (a==MacAxis::Y && j==1 && i<2) return i==0 ? -.03125 : .03125;
        return 0.;
    }
    VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace f) const override
    {
        if (a==MacAxis::X && i==n/2) f.areaM2=0;
        if (!f.areaM2) return f;
        const double back=exact(i-(a==MacAxis::X),j-(a==MacAxis::Y),k-(a==MacAxis::Z));
        f.speed=loop(a,i,j)+dt*n*(exact(i,j,k)-back)/1000.;
        return f;
    }
};

double divergence(const MacGrid& grid,int i,int j,int k)
{
    const auto flux=[&](MacAxis axis,int x,int y,int z) {
        const auto* f=grid.Face(axis,x,y,z);
        return f->speed*f->areaM2;
    };
    const double dx=grid.Config().dx;
    return ((flux(MacAxis::X,i+1,j,k)-flux(MacAxis::X,i,j,k))+
            (flux(MacAxis::Y,i,j+1,k)-flux(MacAxis::Y,i,j,k))+
            (flux(MacAxis::Z,i,j,k+1)-flux(MacAxis::Z,i,j,k)))/
           (dx*dx*dx*grid.Cell(i,j,k)->beta);
}

void cavities(int n,int hz)
{
    const double dt=1./hz;
    Cavities seed(n,dt);
    DomainWorld world;
    REQUIRE(world.Prepare({{box(n),&seed}}));
    const auto before=world.AcquireSnapshot();
    const auto first=advance(world,dt,inputs(world));
    const auto second=advance(world,2*dt,inputs(world));
    const auto& g=*first->Find(1);
    const auto& again=*second->Find(1);
    const auto& s=g.Projection();
    REQUIRE(s.steps==1 && s.iterations>0 && s.closed==2 && s.components==2);
    double maxP=0,maxU=0,repeat=0,peakDiv=0,initialNorm=0,finalNorm=0;
    for (int k=0;k<n;++k) for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
        maxP=std::max(maxP,std::abs(g.Cell(i,j,k)->pressurePa-seed.exact(i,j,k)));
        const double initial=divergence(*before->Find(1),i,j,k);
        const double finalValue=divergence(g,i,j,k);
        initialNorm+=initial*initial;
        finalNorm+=finalValue*finalValue;
        peakDiv=std::max({peakDiv,dt*std::abs(finalValue),dt*std::abs(divergence(again,i,j,k))});
        for (auto axis:{MacAxis::X,MacAxis::Y,MacAxis::Z}) {
            const double speed=g.Face(axis,i,j,k)->speed;
            maxU=std::max(maxU,std::abs(speed-seed.loop(axis,i,j)));
            repeat=std::max(repeat,std::abs(speed-again.Face(axis,i,j,k)->speed));
        }
        REQUIRE(g.Face(MacAxis::X,n/2,j,k)->speed==0);
    }
    REQUIRE(initialNorm>0);
    const double ratio=std::sqrt(finalNorm/initialNorm);
    std::cout<<std::setprecision(12)<<n<<','<<1./n<<','<<dt<<','<<s.iterations<<','<<s.residual
             <<','<<again.Projection().residual<<','<<ratio<<','<<peakDiv<<','<<maxP<<','<<maxU<<','<<repeat<<"\n";
    REQUIRE(ratio<1.e-7 && peakDiv<=1.e-5 && maxP<1.e-5 && maxU<1.e-8 && repeat<1.e-8);
}

void zero()
{
    struct Offset final : VolumeSeed {
        VolumeCell Cell(int i,int,int,VolumeCell cell) const override
        {
            cell.pressurePa=100+i;
            return cell;
        }
    } seed;
    auto c=box(4);
    c.maxIterations=0;
    DomainWorld world;
    for (double depth:{0.,1.}) {
        c.depthM=depth;
        REQUIRE(world.Prepare({{c,&seed}}));
        const auto state=advance(world,.01,inputs(world));
        const auto& g=*state->Find(1);
        REQUIRE(g.Projection().iterations==0 && g.Projection().residual==0);
        REQUIRE(g.Projection().closed==(depth==0 ? 0u : 1u));
        REQUIRE(g.Cell(3,3,3)->pressurePa==0 && g.Projection().peakSpeed==0);
    }
    c=box(1); c.gravity=9.81;
    REQUIRE(world.Prepare(c));
    const auto isolated=advance(world,.01,inputs(world));
    REQUIRE(isolated->Find(1)->Projection().closed==1 && isolated->Find(1)->Cell(0,0,0)->pressurePa==0);
}

void column()
{
    DomainWorld world;
    auto c=box(8);
    c.nx=2; c.ny=3; c.depthM=.75; c.gravity=3.25;
    c.material=FluidMaterial::Oil();
    REQUIRE(world.Prepare(c));
    const auto first=advance(world,.03,inputs(world));
    const auto& g=*first->Find(1);
    REQUIRE(g.Projection().components==1 && !g.Projection().closed && g.Projection().steps==2);
    for (int k=0;k<8;++k)
        near(g.Cell(1,2,k)->pressurePa,900.*3.25*std::max(0.,.75-(k+.5)/8.),1e-5);
    c.depthM=1;
    REQUIRE(world.Prepare(c));
    const auto full=advance(world,.01,inputs(world));
    const auto& sealed=*full->Find(1);
    REQUIRE(sealed.Projection().closed==1);
    for (int k=0;k<8;++k) near(sealed.Cell(1,2,k)->pressurePa,900.*3.25*(.5-(k+.5)/8.),1e-5);
    near(sealed.Projection().peakSpeed,0.,1e-9);
}

void failure()
{
    auto a=box(8),b=box(8);
    a.gravity=b.gravity=9.81;
    a.depthM=b.depthM=.5;
    b.origin.x=1; b.id=2; b.maxIterations=1;
    DomainWorld world;
    REQUIRE(world.Prepare({{a},{b}}));
    auto in=inputs(world);
    in.mode=VolumeMode::Timeline;
    in.markers={{.01,5,1}};
    VolumeTrial trial;
    REQUIRE(world.TryAdvance(.01,in,trial) && world.Commit(trial));
    const auto initial=world.AcquireSnapshot();
    const auto bytes=world.LiveBytes();
    in=inputs(world);
    in.markers={{.02,6,2}};
    const auto failed=world.TryAdvance(.02,in,trial);
    REQUIRE(failed.status==StepStatus::RetrySmallerDt && failed.region==2 &&
            failed.index<512 && failed.residual>1e-7 && failed.recommendedDt>0);
    REQUIRE(std::string_view(failed.reason)=="pressure iteration limit");
    REQUIRE(initial==world.AcquireSnapshot() && !world.Commit(trial) && trial.Ends().empty());
    REQUIRE(initial->events.size()==1 && initial->events[0].id==5 && initial->time==.01);
    REQUIRE(world.LiveBytes()==bytes);
    for (const auto& g:initial->grids)
        REQUIRE(g->Cell(0,0,0)->pressurePa==0 && !g->Projection().steps);
    b.maxIterations=500;
    REQUIRE(world.Prepare({{a},{b}}));
    auto first=advance(world,.01,inputs(world));
    REQUIRE(first->grids.size()==2 && first->Find(2)->Projection().steps==1);
    near(first->Find(1)->Projection().minFloorPa,4905.,1.e-4);
    near(first->Find(1)->Projection().minFloorPa,first->Find(2)->Projection().minFloorPa,0);
}

void sources()
{
    auto c=box(4);
    c.ny=c.nz=1; c.depthM=.25;
    struct Cut final : VolumeSeed {
        VolumeCell Cell(int i,int,int,VolumeCell cell) const override
        {
            if (i==0) cell.beta=.5;
            return cell;
        }
        VolumeFace Face(MacAxis,int i,int,int,VolumeFace f) const override
        {
            if (i==2) f.areaM2*=.5;
            return f;
        }
    } cut;
    DomainWorld world;
    REQUIRE(world.Prepare({{c,&cut}}));
    auto in=inputs(world);
    in.sources={{1,0,0,0,.002,{.25,0,0}},{1,3,0,0,-.002,{}}};
    const auto after=advance(world,.01,in);
    const auto& g=*after->Find(1);
    const auto& s=g.Projection();
    near(s.injectedKg,.02); near(s.removedKg,.02);
    near(s.sourceImpulseNs.x,.005); near(s.sourceEnergyJ,.000625);
    near(g.Face(MacAxis::X,1,0,0)->speed,.032);
    near(g.Face(MacAxis::X,2,0,0)->speed,.064);
    near(g.Face(MacAxis::X,3,0,0)->speed,.032);
    near(divergence(g,0,0,0),.256);
    near(divergence(g,1,0,0),0.);
    near(divergence(g,3,0,0),-.128);
    near(g.Cell(1,0,0)->pressurePa-g.Cell(2,0,0)->pressurePa,1600.);
    REQUIRE(g.Face(MacAxis::X,0,0,0)->speed==0 && g.Face(MacAxis::X,4,0,0)->speed==0);

    VolumeTrial trial;
    in.revision=after->revision;
    auto bad=in; bad.sources.pop_back();
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::Invalid);
    bad=in; bad.sources[0].flowM3s=NAN;
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::Invalid);
    bad=in; bad.sources[1].region=2;
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::Invalid);
    bad=in; bad.sources[0].i=5;
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::Invalid);
    bad=in; bad.sources[0].velocity.y=INFINITY;
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::Invalid);
    bad=in; bad.sources[0].flowM3s=1; bad.sources[1].flowM3s=-1;
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::RetrySmallerDt);
    bad=in; bad.mode=VolumeMode::Timeline;
    REQUIRE(world.TryAdvance(.02,bad,trial).status==StepStatus::Unsupported);
    REQUIRE(after==world.AcquireSnapshot() && !world.Commit(trial));

    Cavities split(4,.01);
    REQUIRE(world.Prepare({{box(4),&split}}));
    in.revision=world.AcquireSnapshot()->revision;
    REQUIRE(world.TryAdvance(.01,in,trial).status==StepStatus::Invalid);
    c=box(4); c.depthM=.5;
    REQUIRE(world.Prepare(c));
    bad=inputs(world); bad.sources={{1,0,0,0,.001,{}}};
    REQUIRE(world.TryAdvance(.01,bad,trial).status==StepStatus::Unsupported);
    bad.sources[0].k=2;
    REQUIRE(world.TryAdvance(.01,bad,trial).status==StepStatus::Invalid);
}


void irregular()
{
    // One sealed pocket and one vented pocket in a non-cubic box. Off-centre
    // obstructions, varying open volumes and apertures exercise all six sides.
    struct Geometry final : VolumeSeed {
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            if (i==4 || (i==7 && j==3 && k<3)) return {0,0,0};
            cell.alpha=(i<4 || k<=2+(i+j)%3) ? 1 : 0;
            cell.beta=.25+.25*((i+2*j+k)%4);
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace f) const override
        {
            if (f.areaM2>0) {
                f.areaM2*=.25+.25*((i+2*j+3*k)%4);
                f.speed=.001*((i*7+j*3+k*5+int(a))%11-5);
            }
            return f;
        }
    } seed;
    auto c=box(10);
    c.ny=7; c.nz=6; c.depthM=.5;
    c.maxDt=.005;
    DomainWorld world;
    REQUIRE(world.Prepare({{c,&seed}}));
    const auto original=world.AcquireSnapshot();
    auto in=inputs(world);
    in.markers={{.013,1,1},{.01,2,1}};
    VolumeTrial pending;
    REQUIRE(world.TryAdvance(.025,in,pending));
    REQUIRE(pending.Ends().size()==6 && pending.Ends()[2]==.013);
    auto result=advance(world,.025,in);
    REQUIRE(!world.Commit(pending));
    pending.Discard();
    const auto& g=*result->Find(1);
    REQUIRE(g.Projection().closed==1 && g.Projection().components==2);
    REQUIRE(g.Projection().steps==6 && result->events[0].id==2);
    REQUIRE(world.Prepare({{c,&seed}}));
    in.revision=world.AcquireSnapshot()->revision;
    const auto repeated=advance(world,.025,in);
    const auto& other=*repeated->Find(1);
    double peak=0;
    for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
        const auto* cell=g.Cell(i,j,k);
        REQUIRE(cell->pressurePa==other.Cell(i,j,k)->pressurePa);
        REQUIRE(cell->alpha==original->Find(1)->Cell(i,j,k)->alpha);
        if (!cell->alpha) REQUIRE(cell->pressurePa==0);
        else peak=std::max(peak,std::abs(divergence(g,i,j,k)));
        for (auto axis:{MacAxis::X,MacAxis::Y,MacAxis::Z}) {
            const auto* f=g.Face(axis,i,j,k);
            REQUIRE(f->speed==other.Face(axis,i,j,k)->speed);
            if (!f->areaM2) REQUIRE(!f->speed);
        }
    }
    REQUIRE(peak*.005<1.e-5 && g.Projection().peakSpeed>0);
}

void precision()
{
    DomainWorld world;
    auto c=box(10);
    c.depthM=.3;
    c.gravity=9.81;
    REQUIRE(world.Prepare(c));
    const auto snapshot=advance(world,.01,inputs(world));
    const auto* grid=snapshot->Find(1);
    near(grid->Projection().maxFloorPa,2943.,1.e-4);
    near(grid->MassKg(),300.);
    c.depthM=.3000001;
    REQUIRE(world.Prepare(c));
    VolumeTrial trial;
    REQUIRE(world.TryAdvance(.01,inputs(world),trial).status==StepStatus::Unsupported);
}

void limits()
{
    auto c=box(4);
    VolumeBudget budget;
    REQUIRE(MacGrid::Estimate(c,budget) && budget.projectionBytes>0);
    const auto needed=budget.bytes*2+budget.projectionBytes;
    DomainWorld tight(needed-1),exact(needed);
    VolumeTrial trial;
    REQUIRE(tight.Prepare(c));
    REQUIRE(tight.TryAdvance(.01,inputs(tight),trial).status==StepStatus::OutOfBudget);
    REQUIRE(tight.LiveBytes()==budget.bytes);
    REQUIRE(exact.Prepare(c) && exact.TryAdvance(.01,inputs(exact),trial));
    REQUIRE(exact.LiveBytes()==2*budget.bytes);
    VolumeTrial extra;
    REQUIRE(exact.TryAdvance(.01,inputs(exact),extra).status==StepStatus::OutOfBudget);
    trial.Discard();
    REQUIRE(exact.LiveBytes()==budget.bytes);
    REQUIRE(exact.TryAdvance(.01,inputs(exact),trial) && exact.Reset() && !exact.Commit(trial));
    trial.Discard();
    REQUIRE(!exact.LiveBytes());
    c.maxIterations=-1;
    REQUIRE(!exact.Prepare(c));
    c=box(4); c.pressureTolerance=INFINITY;
    REQUIRE(!exact.Prepare(c));
    c=box(4); c.divergenceTolerance=-.1;
    REQUIRE(!exact.Prepare(c));
    c=box(4); c.depthM=.6;
    REQUIRE(exact.Prepare(c));
    REQUIRE(exact.TryAdvance(.01,inputs(exact),trial).status==StepStatus::Unsupported);
    struct Moving final : VolumeSeed {
        VolumeFace Face(MacAxis,int,int,int,VolumeFace f) const override
        {
            if (!f.areaM2) f.speed=f.wallSpeed=.1;
            return f;
        }
    } moving;
    REQUIRE(exact.Prepare({{box(4),&moving}}));
    REQUIRE(exact.TryAdvance(.01,inputs(exact),trial).status==StepStatus::Unsupported);
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Cavities") cavities(20,60);
    else if (name=="Zero") zero();
    else if (name=="Column") column();
    else if (name=="Failure") failure();
    else if (name=="Sources") sources();
    else if (name=="Limits") limits();
    else if (name=="Irregular") irregular();
    else if (name=="Precision") precision();
    else if (name=="Convergence") {
        std::cout<<"N,dx_m,dt_s,iterations,residual,repeatResidual,divRatio,maxDivDt,maxPressureError_Pa,"
                    "maxVelocityError_m_s,repeatChange_m_s\n";
        for (int n:{20,40,80}) for (int hz:{60,120}) cavities(n,hz);
    }
    else return 2;
    return 0;
}
