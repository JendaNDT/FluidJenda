#include "FluidJenda/Volume3D.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;
#define REQUIRE(expr) do { if (!(expr)) { std::cerr<<__LINE__<<": " #expr "\n"; std::exit(1); } } while (false)
void near(double value,double expected,double epsilon=1.e-11)
{
    if (!(std::abs(value-expected)<=epsilon)) std::cerr<<value<<" vs "<<expected<<" delta="<<value-expected<<"\n";
    REQUIRE(std::abs(value-expected)<=epsilon);
}

VolumeConfig box(int n)
{
    VolumeConfig c;
    c.id=1; c.dx=1./n; c.nx=c.ny=c.nz=n;
    c.gravity=0; c.maxDt=.01;
    return c;
}

VolumeInputs input(const DomainWorld& world,VolumeMode mode=VolumeMode::FreeSurface)
{
    VolumeInputs in;
    in.mode=mode;
    in.revision=world.AcquireSnapshot()->revision;
    return in;
}

VolumeSnapshot accept(DomainWorld& world,double t,const VolumeInputs& in)
{
    const auto before=world.AcquireSnapshot();
    VolumeTrial trial;
    const auto result=world.TryAdvance(t,in,trial);
    if (!result) std::cerr<<result.reason<<" idx="<<result.index<<" dt="<<result.recommendedDt<<"\n";
    REQUIRE(result && before==world.AcquireSnapshot());
    REQUIRE(world.Commit(trial) && !world.Commit(trial));
    const auto state=world.AcquireSnapshot();
    REQUIRE(state->time==t && state->revision==before->revision+1);
    for (const auto& grid:state->grids) {
        const auto& c=grid->Config();
        double sum=0;
        for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
            const auto& cell=*grid->Cell(i,j,k);
            REQUIRE(cell.alpha>=0 && cell.alpha<=1 && std::isfinite(cell.pressurePa));
            if (cell.beta==0) REQUIRE(!cell.alpha);
            sum+=cell.alpha*cell.beta;
            for (auto a:{MacAxis::X,MacAxis::Y,MacAxis::Z}) {
                const auto* f=grid->Face(a,i,j,k);
                REQUIRE(std::isfinite(f->speed));
                if (!f->areaM2) REQUIRE(!f->speed);
            }
        }
        near(sum*c.dx*c.dx*c.dx,grid->VolumeM3(),1.e-10);
        near(grid->MassKg(),before->Find(c.id)->MassKg(),1.e-7);
        REQUIRE(grid->Transport().sweeps>0 && grid->Transport().minAlpha>=0 &&
                grid->Transport().maxAlpha<=1 && grid->Transport().maxCourant<=.40000001);
    }
    return state;
}

void periodic()
{
    struct Strip final : VolumeSeed {
        VolumeCell Cell(int i,int,int,VolumeCell cell) const override
        {
            cell.alpha=i==6 || i==7 ? 1 : 0;
            return cell;
        }
    } strip;
    DomainWorld world;
    auto c=box(8); c.ny=2; c.nz=1;
    REQUIRE(world.Prepare({{c,&strip}}));
    auto in=input(world,VolumeMode::Advection);
    in.motion.velocity.x=2.5;
    auto state=accept(world,.01,in);
    near(state->Find(1)->Cell(6,0,0)->alpha,.8);
    near(state->Find(1)->Cell(0,0,0)->alpha,.2);
    in.revision=state->revision;
    state=accept(world,.4,in);
    for (int i=0;i<8;++i) near(state->Find(1)->Cell(i,0,0)->alpha,i>=6 ? 1 : 0);
    in.revision=state->revision; in.motion.velocity.x=-2.5;
    state=accept(world,.41,in);
    near(state->Find(1)->Cell(7,0,0)->alpha,.8);
    near(state->Find(1)->Cell(5,0,0)->alpha,.2);
}

struct Sliding final : VolumeSeed {
    VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
    {
        cell.alpha=i>=3 && i<=5 && j>=3 && j<=5 && k>=3 && k<=5 ? 1 : 0;
        return cell;
    }
    VolumeFace Face(MacAxis a,int,int,int,VolumeFace f) const override
    {
        if (f.areaM2) f.speed=a==MacAxis::X ? .4 : a==MacAxis::Y ? -.3 : -.2;
        return f;
    }
};

Point3 impulse(const MacGrid& grid)
{
    const auto& c=grid.Config();
    Point3 result;
    for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
        const auto* cell=grid.Cell(i,j,k);
        const Point3 u{grid.Face(MacAxis::X,i,j,k)->speed+grid.Face(MacAxis::X,i+1,j,k)->speed,
                       grid.Face(MacAxis::Y,i,j,k)->speed+grid.Face(MacAxis::Y,i,j+1,k)->speed,
                       grid.Face(MacAxis::Z,i,j,k)->speed+grid.Face(MacAxis::Z,i,j,k+1)->speed};
        result=result+u*(.5*cell->alpha);
    }
    return result*c.material.MassKg(c.dx*c.dx*c.dx);
}

void momentum()
{
    DomainWorld world;
    Sliding seed;
    auto c=box(10);
    REQUIRE(world.Prepare({{c,&seed}}));
    const auto initial=world.AcquireSnapshot();
    const auto before=impulse(*initial->Find(1));
    auto state=accept(world,.05,input(world));
    const auto& grid=*state->Find(1);
    const auto after=impulse(grid);
    near(before.x,10.8); near(before.y,-8.1); near(before.z,-5.4);
    near(after.x,before.x,1.e-8); near(after.y,before.y,1.e-8); near(after.z,before.z,1.e-8);
    REQUIRE(grid.Cell(6,4,4)->alpha>0 && grid.Cell(4,2,4)->alpha>0 && grid.Cell(4,4,2)->alpha>0);
    REQUIRE(initial->Find(1)->Cell(6,4,4)->alpha==0);
}

double vortex(double mu)
{
    struct Vortex final : VolumeSeed {
        VolumeFace Face(MacAxis axis,int i,int j,int,VolumeFace f) const override
        {
            if (f.areaM2 && axis==MacAxis::X) f.speed=j ? -.25 : .25;
            if (f.areaM2 && axis==MacAxis::Y) f.speed=i ? .25 : -.25;
            return f;
        }
    } seed;
    auto c=box(2); c.nz=1; c.depthM=.5;
    REQUIRE(FluidMaterial::TryCustom(8,1000,mu,c.material));
    DomainWorld world;
    REQUIRE(world.Prepare({{c,&seed}}));
    auto state=accept(world,.01,input(world));
    const auto& g=*state->Find(1);
    const double u=g.Face(MacAxis::X,1,0,0)->speed;
    near(g.Face(MacAxis::X,1,1,0)->speed,-u);
    near(g.Face(MacAxis::Y,1,1,0)->speed,u);
    near(g.Face(MacAxis::Y,0,1,0)->speed,-u);
    return u;
}

void viscosity()
{
    const double inviscid=vortex(0),viscous=vortex(500);
    REQUIRE(inviscid>viscous && viscous>0);
    near(viscous/inviscid,1.-2*.5*.01/.25);
}

void reject(DomainWorld& world,const VolumeInputs& in,StepStatus expected)
{
    const auto state=world.AcquireSnapshot();
    VolumeTrial trial;
    const auto result=world.TryAdvance(state->time+.01,in,trial);
    REQUIRE(result.status==expected);
    if (expected==StepStatus::RetrySmallerDt) REQUIRE(result.recommendedDt>0 && result.recommendedDt<.01);
    REQUIRE(!world.Commit(trial) && world.AcquireSnapshot()==state);
}

void guards()
{
    auto c=box(8); c.depthM=.21;
    DomainWorld world;
    REQUIRE(world.Prepare({{c,nullptr}}));
    auto in=input(world,VolumeMode::Advection);
    in.motion.velocity.x=20.;
    reject(world,in,StepStatus::RetrySmallerDt);
    in.motion.velocity.x=NAN;
    reject(world,in,StepStatus::Invalid);
    in=input(world);
    in.motion.angularVelocity.z=1;
    reject(world,in,StepStatus::Unsupported);
    in=input(world);
    in.gates={{2,2,1}};
    reject(world,in,StepStatus::Invalid);
    in.gates={{1,8,1}};
    reject(world,in,StepStatus::Invalid);
    in.gates={{1,2,-1}};
    reject(world,in,StepStatus::Invalid);
    in.gates={{1,2,1},{1,2,2}};
    reject(world,in,StepStatus::Conflict);
    in.gates.clear();
    auto state=accept(world,.01,in);
    near(state->Find(1)->Cell(1,2,1)->alpha,.68);
    reject(world,in,StepStatus::Conflict);

    // The projected and transported fields coexist during a trial.
    const auto& b=state->Find(1)->Budget();
    REQUIRE(b.transportBytes>0);
    DomainWorld tiny(2*b.bytes+b.projectionBytes+b.transportBytes-1);
    REQUIRE(tiny.Prepare(c));
    reject(tiny,input(tiny),StepStatus::OutOfBudget);
    REQUIRE(tiny.LiveBytes()==b.bytes);
    accept(tiny,.01,input(tiny,VolumeMode::Advection));

    struct Cut final : VolumeSeed {
        VolumeCell Cell(int i,int,int,VolumeCell cell) const override
        {
            if (!i) cell.beta=.5;
            return cell;
        }
    } cut;
    REQUIRE(world.Prepare({{c,&cut}}));
    reject(world,input(world),StepStatus::Unsupported);
    reject(world,input(world,VolumeMode::Advection),StepStatus::Unsupported);

    // Horizontal surface 0.18 cells above the last wet centre.
    c.gravity=9.81;
    REQUIRE(world.Prepare(c));
    state=accept(world,.5,input(world));
    near(state->Find(1)->Cell(3,3,1)->alpha,.68,1.e-8);
    near(state->Find(1)->Cell(3,3,0)->pressurePa,9810*(.21-.5*c.dx),1.e-4);
    REQUIRE(state->Find(1)->Projection().peakSpeed<1.e-7);
}

void gates()
{
    struct Dam final : VolumeSeed {
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            cell.alpha=i<4 && k<4 ? 1 : 0;
            return cell;
        }
    } dam;
    DomainWorld world;
    auto c=box(8); c.gravity=9.81;
    auto d=c; d.id=2; d.origin.x=2;
    REQUIRE(world.Prepare({{c,&dam},{d,&dam}}));
    auto in=input(world);
    in.gates={{1,4,0},{2,4,0}};
    auto closed=accept(world,.01,in);
    near(closed->Find(1)->Cell(4,0,0)->alpha,0);
    in=input(world);
    in.gates={{1,4,2},{2,4,9}};
    reject(world,in,StepStatus::Invalid);
    near(world.AcquireSnapshot()->Find(1)->Face(MacAxis::X,4,0,0)->areaM2,0);
    in.gates.pop_back();
    auto open=accept(world,.02,in);
    REQUIRE(open->Find(1)->Cell(4,0,0)->alpha>0);
    near(open->Find(2)->Cell(4,0,0)->alpha,0);
    for (int j=0;j<c.ny;++j) for (int k=0;k<c.nz;++k) {
        near(open->Find(1)->Face(MacAxis::X,4,j,k)->areaM2,k<2 ? c.dx*c.dx : 0);
        near(closed->Find(1)->Face(MacAxis::X,4,j,k)->areaM2,0);
    }
    in=input(world);
    in.gates={{1,4,0}};
    auto again=accept(world,.03,in);
    near(again->Find(1)->Face(MacAxis::X,4,0,0)->speed,0);
}

void rigid()
{
    // Independent long run through the pressure solver, not the
    // prescribed-motion path. The velocity is constant on the parcel.
    struct Drift final : VolumeSeed {
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            cell.alpha=i>=2 && i<5 && j==4 && k==3 ? 1 : 0;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (face.areaM2 && a==MacAxis::X) face.speed=.005;
            return face;
        }
    } drift;
    DomainWorld tank;
    auto config=box(10);
    config.maxDt=.1;
    REQUIRE(tank.Prepare({{config,&drift}}));
    const auto initial=tank.AcquireSnapshot();
    for (int time=1;time<=60;++time) {
        const auto state=accept(tank,time,input(tank));
        const auto& g=*state->Find(1);
        REQUIRE(g.Transport().remaps==g.Projection().steps);
        const double left=2+.05*time;
        for (int i=0;i<10;++i)
            near(g.Cell(i,4,3)->alpha,std::max(0.,std::min(i+1.,left+3)-std::max(double(i),left)));
    }
    REQUIRE(initial->Find(1)->Cell(2,4,3)->alpha==1.);
    const auto& budget=initial->Find(1)->Budget();
    REQUIRE(tank.LiveBytes()==2*budget.bytes+budget.cells*sizeof(double));
    REQUIRE(tank.Reset() && tank.LiveBytes()==budget.bytes);

    struct Pixel final : VolumeSeed {
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            cell.alpha=i==5 && j==5 && k==5 ? .75 : 0.;
            return cell;
        }
    } pixel;
    // The overlap of two concentric unit squares at 45 degrees is
    // 2(sqrt(2)-1). The four cut-off corners must all reappear.
    for (int a=0;a<3;++a) {
        DomainWorld world;
        REQUIRE(world.Prepare({{box(11),&pixel}}));
        auto in=input(world,VolumeMode::Advection);
        in.motion.centre={.5,.5,.5};
        const double w=std::acos(-1.)/2;
        in.motion.angularVelocity={a==0 ? w : 0.,a==1 ? w : 0.,a==2 ? w : 0.};
        auto mid=accept(world,.5,in);
        const auto& g=*mid->Find(1);
        const double area=.75*2*(std::sqrt(2.)-1.);
        near(g.Cell(5,5,5)->alpha,area);
        for (int d=0;d<3;++d) for (int s:{-1,1}) {
            int p[]={5,5,5};
            p[d]+=s;
            near(g.Cell(p[0],p[1],p[2])->alpha,d==a ? 0. : (.75-area)/4);
        }
        in.motion.angularVelocity=in.motion.angularVelocity*(-1);
        in.revision=mid->revision;
        const auto last=accept(world,1.,in);
        near(last->Find(1)->Cell(5,5,5)->alpha,.75);
        near(g.Cell(5,5,5)->alpha,area);
    }

    // One long call and many short ones must give the same *noninteger*
    // displacement after multiple wraps and a change of direction.
    DomainWorld first,second;
    auto c=box(11);
    for (auto* world:{&first,&second}) {
        REQUIRE(world->Prepare({{c,&pixel}}));
        for (int k=1;k<=61;++k) {
            if (world==&first && k<60) continue;
            auto in=input(*world,VolumeMode::Advection);
            in.motion.velocity=k<=60 ? Point3{.31,-.27,.065} : Point3{-.12,.15,-.1};
            const auto state=accept(*world,k,in);
            REQUIRE(state->Find(1)->Transport().remaps==1);
        }
    }
    const auto& a=*first.AcquireSnapshot()->Find(1);
    const auto& b=*second.AcquireSnapshot()->Find(1);
    for (int k=0;k<11;++k) for (int j=0;j<11;++j) for (int i=0;i<11;++i)
        near(a.Cell(i,j,k)->alpha,b.Cell(i,j,k)->alpha,1.e-12);
    // Displacement in cells is (203.28,-176.55,41.8).
    near(a.Cell(10,4,3)->alpha,.75*.72*.55*.8,1.e-12);

    // Multi-axis and seam-crossing rotations take the local PLIC path.
    auto in=input(first,VolumeMode::Advection);
    in.motion.angularVelocity.z=.1;
    auto result=accept(first,61.01,in);
    REQUIRE(result->Find(1)->Transport().remaps==0);
    in=input(first,VolumeMode::Advection);
    in.motion.angularVelocity={.05,.05,.05};
    result=accept(first,61.02,in);
    REQUIRE(result->Find(1)->Transport().remaps==0);
}

void wall()
{
    auto c=box(10);
    c.gravity=9.81;
    c.depthM=.575;
    c.pressureTolerance=1.e-12;
    DomainWorld world;
    REQUIRE(world.Prepare(c));
    auto in=input(world);
    in.walls={{1,MacAxis::Z,0,0,0,-.4,-.4},
              {1,MacAxis::X,0,2,2,0,.25},
              {1,MacAxis::X,9,2,2,0,.25,-1},
              {1,MacAxis::Y,3,0,9}};
    const auto state=accept(world,.05,in);
    const auto& p=state->Find(1)->Projection();
    const double bed=9810*c.depthM,side=9810*(c.depthM-.275);
    const double expected[]={bed,side,side,0.};
    for (int i=0;i<4;++i) {
        near(p.walls[i].pressurePa,expected[i],1.e-4);
        near(p.walls[i].impulsePaS,.05*expected[i],1.e-5);
        near(p.walls[i].peakPa,expected[i],1.e-4);
    }
    in.revision=state->revision;
    auto next=accept(world,.06,in);
    near(next->Find(1)->Projection().walls[0].impulsePaS,.01*bed,1.e-5);
    near(p.walls[0].impulsePaS,.05*bed,1.e-5);
    in.revision=next->revision;
    in.walls[0].k=1;
    reject(world,in,StepStatus::Invalid);
    in.walls[0].k=0;
    in.walls[0].v=NAN;
    reject(world,in,StepStatus::Invalid);
    in.walls.clear();
    in.walls.resize(ProjectionStats::MaxProbes+1);
    reject(world,in,StepStatus::OutOfBudget);
    in.walls={{2,MacAxis::X,0,0,0}};
    reject(world,in,StepStatus::Invalid);
    in.mode=VolumeMode::Advection;
    reject(world,in,StepStatus::Unsupported);
}

void impact()
{
    // A downward plug stopped by an impermeable bottom. In the first
    // projection the discrete pressure gradient cancels the velocity.
    // The following resting substeps must not erase the pressure impulse.
    struct Plug final : VolumeSeed {
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace f) const override
        {
            if (a==MacAxis::Z && f.areaM2) f.speed=-1.;
            return f;
        }
    } seed;
    double errors[3]{};
    int index=0;
    for (int n:{10,20,40}) {
        auto c=box(n);
        c.nx=c.ny=1;
        c.depthM=.5;
        c.maxDt=.005;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&seed}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0}};
        auto state=accept(world,.02,in);
        const auto& reading=state->Find(1)->Projection().walls[0];
        near(reading.wetFraction,1.);
        near(reading.pressurePa,0.,1.e-5);
        near(reading.peakTime,.005);
        near(reading.peakPa*c.maxDt,reading.impulsePaS,1.e-6);
        near(reading.impulsePaS,1000*(.5-.375*c.dx),1.e-5);
        errors[index++]=std::abs(reading.impulsePaS-500.);
        const auto total=reading.impulsePaS;
        REQUIRE(world.Prepare({{c,&seed}}));
        double sampled=0;
        for (int i=1;i<=4;++i) {
            in.revision=world.AcquireSnapshot()->revision;
            auto split=accept(world,i*c.maxDt,in);
            sampled+=split->Find(1)->Projection().walls[0].impulsePaS;
        }
        near(sampled,total,1.e-6);
        // A rigid stop is an impulse in the incompressible limit. Its
        // height scales as 1/dt while the integrated load stays fixed.
        c.maxDt*=.5;
        REQUIRE(world.Prepare({{c,&seed}}));
        in.revision=world.AcquireSnapshot()->revision;
        auto finer=accept(world,.02,in);
        const auto& fine=finer->Find(1)->Projection().walls[0];
        near(fine.impulsePaS,total,1.e-6);
        near(fine.peakPa/reading.peakPa,2.,1.e-6);
    }
    REQUIRE(errors[2]<errors[1] && errors[1]<errors[0] && errors[2]<10);

    auto c=box(10);
    c.gravity=9.81;
    c.depthM=.075;
    DomainWorld shallow;
    REQUIRE(shallow.Prepare(c));
    auto in=input(shallow);
    in.walls={{1,MacAxis::Z,0,0,0},{1,MacAxis::X,0,0,0},{1,MacAxis::X,0,0,1},
              {1,MacAxis::X,0,0,0,0.,.25},{1,MacAxis::X,0,0,1,0.,-.5},
              {1,MacAxis::X,0,0,0,0.,.5},{1,MacAxis::X,9,0,0,.25,.25,-1}};
    auto state=accept(shallow,.01,in);
    const auto& readings=state->Find(1)->Projection().walls;
    near(readings[0].wetFraction,1.);
    near(readings[0].pressurePa,9810*.075,1.e-5);
    near(readings[1].wetFraction,.75);
    near(readings[1].impulsePaS,.75*readings[1].unweightedImpulsePaS);
    near(readings[2].wetFraction,0.);
    near(readings[2].pressurePa,0.);
    // At 3/4 depth a footprint starting 1/4 layer above the bottom
    // covers half a wet face. Both anchors for the same patch agree.
    near(readings[3].wetFraction,.5);
    near(readings[3].pressurePa,9810*.0125,1.e-5);
    near(readings[4].wetFraction,.25);
    near(readings[4].pressurePa,readings[5].pressurePa,1.e-5);
    near(readings[6].wetFraction,.5);
    near(readings[6].pressurePa,readings[3].pressurePa,1.e-5);

    // At a wall, a linear VOF ramp with identical differences per unit
    // length along X and Z has a 45 degree normal. The reconstructed
    // triangle of area 1/8 occupies half the face at its wet edge.
    struct Ramp final : VolumeSeed {
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            cell.alpha=std::clamp(.125-.1*(i+k-2),0.,1.);
            return cell;
        }
    } ramp;
    c.gravity=0;
    REQUIRE(shallow.Prepare({{c,&ramp}}));
    in=input(shallow);
    in.walls={{1,MacAxis::X,0,1,2}};
    auto corner=accept(shallow,.01,in);
    near(corner->Find(1)->Projection().walls[0].wetFraction,.5);
}

void air()
{
    // A one-cell liquid piston moving down at U over a gas column of
    // height H. Both free surfaces lie half a cell from the wet centre.
    // V = U - p dt / (rho dx), p = K dt V / H. The result is independent
    // of the piston area. A side passage to the top must release the gas.
    struct Piston final : VolumeSeed {
        int floor=2;
        double opening=0, speed=.2;
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            if (k==floor) cell.alpha=i==0 ? 1-opening : 1;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-speed;
            return face;
        }
    } seed;
    for (int layers:{1,3}) for (double dt:{.001,.002}) for (double u:{-.1,.2}) {
        auto c=box(10);
        c.nx=7; c.ny=3; c.nz=6;
        c.pressureTolerance=1.e-12;
        seed.speed=u;
        seed.floor=layers;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&seed}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,6,2,0},{1,MacAxis::X,0,0,0}};
        const auto initial=world.AcquireSnapshot();
        const auto state=accept(world,dt,in);
        const auto& g=*state->Find(1);
        const auto& stats=g.Projection();
        REQUIRE(stats.maxPockets==1);
        const double expected=u/(layers*c.dx/(dt*c.airBulkPa)+dt/(1000*c.dx));
        near(stats.maxAbsGasPa,std::abs(expected),1.e-6);
        for (int i=0;i<2;++i) {
            near(stats.walls[i].pressurePa,expected,1.e-6);
            near(stats.walls[i].impulsePaS,dt*expected,1.e-8);
            near(stats.walls[i].gasImpulsePaS,dt*expected,1.e-8);
            near(stats.walls[i].filmImpulsePaS,0.);
            near(stats.walls[i].wetFraction,0.);
        }
        near(g.Cell(3,1,0)->gasPa,expected,1.e-6);
        near(initial->Find(1)->Cell(3,1,0)->gasPa,0.);
        near(g.Cell(3,1,layers)->pressurePa,.5*expected,1.e-6);
        in.revision=state->revision;
        VolumeTrial discard;
        REQUIRE(world.TryAdvance(2*dt,in,discard));
        discard.Discard();
        REQUIRE(world.AcquireSnapshot()==state);
        near(g.Cell(3,1,0)->gasPa,expected,1.e-6);
        // Opening a vertical channel also vents the far side of the cavity.
        for (double gap:{1.,.5,.01}) {
            seed.opening=gap;
            REQUIRE(world.Prepare({{c,&seed}}));
            in.revision=world.AcquireSnapshot()->revision;
            auto vent=accept(world,dt,in);
            REQUIRE(vent->Find(1)->Projection().maxPockets==0);
            near(vent->Find(1)->Projection().walls[0].pressurePa,0.);
        }
        seed.opening=0;
        c.airBulkPa=0;
        REQUIRE(world.Prepare({{c,&seed}}));
        in.revision=world.AcquireSnapshot()->revision;
        auto off=accept(world,dt,in);
        near(off->Find(1)->Projection().walls[0].gasImpulsePaS,0.);
        c.airBulkPa=NAN;
        REQUIRE(world.Prepare(c).status==StepStatus::Invalid);
    }

    // Two independent pistons pressurise and expand their chambers.
    // The solid divider runs through both gas and water.
    struct Pair final : VolumeSeed {
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k==2 ? 1 : 0;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::X && i==3) face.areaM2=0;
            if (a==MacAxis::Z && face.areaM2) face.speed=i<3 ? -.1 : .1;
            return face;
        }
    } pair;
    DomainWorld tank;
    auto c=box(10);
    c.nx=7; c.ny=2; c.nz=5; c.maxDt=.001;
    REQUIRE(tank.Prepare({{c,&pair}}));
    auto in=input(tank);
    in.walls={{1,MacAxis::Z,0,0,0},{1,MacAxis::Z,6,0,0}};
    const auto a=accept(tank,.001,in);
    const auto& p=a->Find(1)->Projection();
    REQUIRE(p.maxPockets==2 && p.walls[0].pressurePa>0);
    near(p.walls[0].pressurePa,-p.walls[1].pressurePa,1.e-6);
    in.revision=a->revision;
    const auto b=accept(tank,.002,in);
    const auto& next=b->Find(1)->Projection();
    REQUIRE(next.maxPockets==2 && next.walls[0].pressurePa>p.walls[0].pressurePa);
    // Verify that split steps and a batched solve carry the same gas state.
    REQUIRE(tank.Prepare({{c,&pair}}));
    in.revision=tank.AcquireSnapshot()->revision;
    const auto both=accept(tank,.002,in);
    for (int side:{0,1}) {
        const auto& sensor=both->Find(1)->Projection().walls[side];
        near(sensor.gasImpulsePaS,p.walls[side].gasImpulsePaS+next.walls[side].gasImpulsePaS,1.e-7);
        near(sensor.pressurePa,next.walls[side].pressurePa,1.e-6);
    }

    // The gate isolates gas under a piston from a dry, open shaft. A
    // rejected opening must leave both the old gas load and seal intact.
    struct Shaft final : VolumeSeed {
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k==2 && i<3 ? 1 : 0;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::X && i==3) face.areaM2=0;
            if (a==MacAxis::Z && face.areaM2 && i<3) face.speed=-.1;
            return face;
        }
    } shaft;
    REQUIRE(tank.Prepare({{c,&shaft}}));
    in=input(tank);
    in.walls={{1,MacAxis::Z,0,0,0}};
    const auto trapped=accept(tank,.002,in);
    const auto& old=trapped->Find(1)->Projection();
    REQUIRE(old.maxPockets==1 && old.walls[0].gasImpulsePaS>0);
    in.revision=trapped->revision;
    in.gates={{1,3,1}};
    in.walls.push_back({1,MacAxis::X,3,0,0});
    reject(tank,in,StepStatus::Invalid);
    REQUIRE(trapped==tank.AcquireSnapshot() && trapped->Find(1)->Cell(1,1,0)->gasPa>0);
    in.walls.pop_back();
    const auto open=accept(tank,.003,in);
    const auto& released=open->Find(1)->Projection();
    REQUIRE(released.maxPockets==0);
    near(released.walls[0].gasImpulsePaS,0.);
    near(open->Find(1)->Cell(1,1,0)->gasPa,0.);
    REQUIRE(trapped->Find(1)->Cell(1,1,0)->gasPa>0);

    // Independent small-displacement limit over many time steps. For a
    // piston of areal mass M over a gas depth H, M x'' = -K x/H.
    // Integrate to near a quarter period, where the pressure peaks.
    seed.floor=2;
    seed.speed=.001;
    c.nx=2; c.ny=1; c.nz=5;
    const double omega=std::sqrt(c.airBulkPa/(.2*100.));
    const double amplitude=seed.speed*100.*omega;
    double previous=1.;
    for (double dt:{.001,.0005,.00025}) {
        c.maxDt=dt;
        REQUIRE(tank.Prepare({{c,&seed}}));
        in=input(tank);
        in.walls={{1,MacAxis::Z,0,0,0}};
        const auto state=accept(tank,.018,in);
        const auto& measured=state->Find(1)->Projection().walls[0];
        const double pressure=amplitude*std::sin(.018*omega);
        const double impulse=100.*seed.speed*(1-std::cos(.018*omega));
        const double error=std::abs(measured.pressurePa/pressure-1);
        std::cout<<"piston dt="<<dt<<" p="<<measured.pressurePa
                 <<" ref="<<pressure<<" impulse="<<measured.impulsePaS
                 <<" ref="<<impulse<<" pressureError="<<error<<"\n";
        REQUIRE(error<previous && error<.08);
        REQUIRE(std::abs(measured.impulsePaS/impulse-1)<.08);
        previous=error;
    }
    REQUIRE(previous<.02);
}

void film()
{
    // A sheet penetrating the bottom cell by f*dx with a gas gap below.
    // The projected speed vanishes, p0 dt = rho U (1 + 1/2) dx.
    struct Sheet final : VolumeSeed {
        double fill=0;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k==0 ? fill : (k==1 ? 1. : 0.);
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-.2;
            return face;
        }
    } sheet;
    for (double dt:{.001,.002}) for (double fill:{.125,.25,.5,.75,1.}) {
        auto c=box(10);
        c.nx=3; c.ny=2; c.nz=4;
        sheet.fill=fill;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&sheet}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,1,0,0,.25,.3}};
        const auto state=accept(world,dt,in);
        const auto& sensor=state->Find(1)->Projection().walls[0];
        near(sensor.gasImpulsePaS,0.);
        near(sensor.wetFraction,fill==1 ? 1. : 0.);
        near(sensor.filmImpulsePaS,fill==1 ? 0. : fill*30.,1.e-7);
        if (fill<1) near(sensor.impulsePaS,sensor.filmImpulsePaS);
        else near(sensor.impulsePaS,32.5,1.e-7);
    }
    // A settled layer thinner than the pressure activation threshold
    // still exerts its full weight. A dry patch carries no such load.
    for (double depth:{0.,.0002,.005,.0099,.01,.025,.065,.09}) {
        auto c=box(10);
        c.gravity=9.81;
        c.depthM=depth;
        c.maxDt=.001;
        DomainWorld world;
        REQUIRE(world.Prepare(c));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,4,4,0,.25,-.25}};
        const auto state=accept(world,.01,in);
        const auto& sensor=state->Find(1)->Projection().walls[0];
        near(sensor.pressurePa,9810*depth,1.e-4);
        near(sensor.impulsePaS,98.1*depth,1.e-6);
        near(sensor.filmImpulsePaS,0.);
        near(sensor.gasImpulsePaS,0.);
        if (depth>0 && depth<.01) {
            near(sensor.wetFraction,1.);
            in.revision=state->revision;
            const auto steady=accept(world,.25,in);
            near(steady->Find(1)->Face(MacAxis::Z,4,4,1)->speed,0.);
            near(steady->Find(1)->Projection().walls[0].impulsePaS,.24*9810*depth,1.e-6);
        }
    }
}

} // namespace

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view group=argv[1];
    if (group=="Periodic") periodic();
    else if (group=="Momentum") momentum();
    else if (group=="Viscosity") viscosity();
    else if (group=="Guards") guards();
    else if (group=="Gates") gates();
    else if (group=="Rigid") rigid();
    else if (group=="Wall") wall();
    else if (group=="Impact") impact();
    else if (group=="Air") air();
    else if (group=="Film") film();
    else return 2;
    return 0;
}
