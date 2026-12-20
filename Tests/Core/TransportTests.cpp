#include "FluidJenda/Volume3D.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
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

// Souvislý list v řezu. Při nenulovém gradientu musí nejprve zasáhnout
// tlaková projekce. Těžiště i hybnost srovnáváme s počáteční diskrétní
// náplní, aby se chyba při vložení listu nepřičítala jeho pohybu.
void sheet(bool balanced)
{
    struct Sheet final : VolumeSeed {
        double dx=0,sign=1,rate=0;
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            const auto part=[&](int j,double low,double high) {
                return std::max(0.,std::min(j+1.,high/dx)-std::max(double(j),low/dx));
            };
            cell.alpha=part(i,.53,.77)*part(k,.43,.55);
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int,int k,VolumeFace face) const override
        {
            if (face.areaM2) {
                if (a==MacAxis::X) face.speed=.7*sign+rate*(i*dx-.65);
                if (a==MacAxis::Z) face.speed=1.2+rate*(k*dx-.49);
            }
            return face;
        }
    } seed;
    std::cout.precision(11);
    std::cout<<"uprava,bunek_m,krok_s,smer,gradient_s_1,chyba_x_m,chyba_z_m,chyba_u_m_s,chyba_w_m_s,vrchol_m,dolet_m\n";
    for (double rate:{0.,-2.,2.}) for (int n:{20,32,40}) for (double dt:{.002,.001,.0005})
    for (double sign:{-1.,1.}) {
        auto c=box(n);
        c.nx=13*n/10; c.ny=1; c.gravity=9.81; c.maxDt=dt;
        c.experimentalImpact=c.experimentalFlight=c.experimentalSpray=true;
        c.experimentalCompact=c.experimentalIsolated=true;
        c.experimentalMomentum=balanced;
        seed.dx=c.dx; seed.rate=rate; seed.sign=sign;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&seed}}));
        double maxX=0,maxZ=0,maxU=0,maxW=0,apex=0,landed=0;
        double x0=0,z0=0,u0=0,w0=0,lastX=0,lastZ=0;
        for (int tick=0;tick<=26;++tick) {
            const double t=.01*tick;
            const auto state=tick ? accept(world,t,input(world)) : world.AcquireSnapshot();
            const auto& g=*state->Find(1);
            double x=0,z=0,u=0,w=0;
            for (int i=0;i<c.nx;++i) for (int k=0;k<c.nz;++k) {
                const double m=g.Cell(i,0,k)->alpha*c.dx*c.dx*c.dx/g.VolumeM3();
                x+=m*(i+.5)*c.dx;
                z+=m*(k+.5)*c.dx;
                u+=.5*m*(g.Face(MacAxis::X,i,0,k)->speed+g.Face(MacAxis::X,i+1,0,k)->speed);
                w+=.5*m*(g.Face(MacAxis::Z,i,0,k)->speed+g.Face(MacAxis::Z,i,0,k+1)->speed);
            }
            if (!tick) { x0=x; z0=z; u0=u; w0=w; }
            maxX=std::max(maxX,std::abs(x-x0-u0*t));
            maxZ=std::max(maxZ,std::abs(z-z0-(w0-.5*c.gravity*t)*t));
            maxU=std::max(maxU,std::abs(u-u0));
            maxW=std::max(maxW,std::abs(w-w0+c.gravity*t));
            apex=std::max(apex,z-z0);
            if (lastZ>z0 && z<=z0) landed=lastX-x0+(x-lastX)*(lastZ-z0)/(lastZ-z);
            lastX=x; lastZ=z;
        }
        std::cout<<balanced<<','<<n<<','<<dt<<','<<sign<<','<<rate<<','<<maxX<<','<<maxZ<<','
                 <<maxU<<','<<maxW<<','<<apex<<','<<landed<<'\n';
        REQUIRE(landed*sign>0);
        if (balanced) {
            REQUIRE(maxU<1.e-10 && maxW<1.e-10);
            REQUIRE(maxX<.005 && maxZ<.005);
            near(apex,w0*w0/(2*c.gravity),.005);
            near(landed,u0*2*w0/c.gravity,.005);
        }
    }
}

// Volný prostorový útvar bez sil od stěn. Počáteční pole tvoří posun,
// rotace a smyk s nulovou divergencí. Vnitřní tlak může měnit tvar,
// nikoli výslednou hybnost. Převod Y platí i při výpočtu těžiště.
void sheet3D()
{
    struct Cloud final : VolumeSeed {
        double dy=0,sign=0;
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            const auto part=[](int t,double low,double high) {
                return std::max(0.,std::min(t+1.,high)-std::max(double(t),low));
            };
            cell.alpha=part(i,8.35,12.25)*part(j,.41/dy+6,.58/dy+6)*part(k,7.2,10.45);
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override
        {
            if (!face.areaM2) return face;
            const double x=(i+.5)*.05-.5,y=(j-6+.5)*dy-.5,z=(k+.5)*.05-.45;
            if (a==MacAxis::X) face.speed=.6-3*y;
            if (a==MacAxis::Y) face.speed=sign*(.45+3*x+z)*.05/dy;
            if (a==MacAxis::Z) face.speed=.9+2*y;
            return face;
        }
    } cloud;
    std::cout<<"protazeni_y,smer,chyba_rychlosti_m_s,chyba_polohy_m,podil_u_sten\n";
    for (double stretch:{1.,1.25,2.}) for (double sign:{-1.,1.}) {
        auto c=box(20);
        c.gravity=9.81;
        // Šest dalších prázdných vrstev na každé straně oddělí
        // i rozptýlený okraj od reakce boční stěny.
        c.ny=int(20/stretch)+12; c.maxDt=.001;
        c.experimentalYScale=stretch;
        c.experimentalImpact=c.experimentalMomentum=true;
        VolumeBudget budget;
        REQUIRE(!MacGrid::Estimate(c,budget));
        c.experimentalFlight=c.experimentalIsolated=c.experimentalCompact=true;
        c.airBulkPa=0;
        cloud.dy=c.dx*stretch; cloud.sign=sign;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&cloud}}));
        double initial[6]{},maxPos=0,maxSpeed=0,maxWall=0;
        for (int tick=0;tick<=10;++tick) {
            const double t=.01*tick;
            const auto state=tick ? accept(world,t,input(world)) : world.AcquireSnapshot();
            const auto& g=*state->Find(1);
            double result[6]{},wall=0;
            for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
                const double m=g.Cell(i,j,k)->alpha*c.dx*c.dx*c.dx/g.VolumeM3();
                if (!m) continue;
                if (!i || !j || !k || i==c.nx-1 || j==c.ny-1 || k==c.nz-1) wall+=m;
                result[0]+=m*(i+.5)*c.dx;
                result[1]+=m*(j+.5)*cloud.dy;
                result[2]+=m*(k+.5)*c.dx;
                for (int axis=0;axis<3;++axis) {
                    const auto a=MacAxis(axis);
                    result[3+axis]+=.5*m*(axis==1 ? stretch : 1.)*
                        (g.Face(a,i,j,k)->speed+g.Face(a,i+(axis==0),j+(axis==1),k+(axis==2))->speed);
                }
            }
            if (!tick) std::copy_n(result,6,initial);
            maxWall=std::max(maxWall,wall);
            for (int a=0;a<3;++a) {
                const double dv=a==2 ? -c.gravity*t : 0.;
                maxSpeed=std::max(maxSpeed,std::abs(result[a+3]-initial[a+3]-dv));
                maxPos=std::max(maxPos,std::abs(result[a]-initial[a]-t*(initial[a+3]+.5*dv)));
            }
        }
        std::cout<<stretch<<','<<sign<<','<<maxSpeed<<','<<maxPos<<','<<maxWall<<'\n';
        REQUIRE(maxWall<1.e-13 && maxSpeed<1.e-10 && maxPos<.005);
    }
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
    // Rozbíhající se proud pod volnou hladinou. Svislá složka přesně
    // vyrovnává vodorovnou divergenci, projekce tu nemá dodat impuls.
    // Mezi třetí a čtvrtou buňkou porovnáme oba sdílené toky hybnosti.
    struct Fan final : VolumeSeed {
        MacAxis axis=MacAxis::X;
        int direction=1;
        double velocity(int j) const {
            constexpr double profile[]={0.,0.,.2,.4,.7,.75,.9,.6,0.,0.};
            return direction*profile[direction>0 ? j : 9-j];
        }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override
        {
            const int h=axis==MacAxis::X ? i : j;
            if (a==axis && !k) face.speed=velocity(h);
            if (a==MacAxis::Z && k==1) face.speed=velocity(h)-velocity(h+1);
            return face;
        }
    } fan;
    for (auto axis:{MacAxis::X,MacAxis::Y}) for (int sign:{-1,1}) {
        fan.axis=axis; fan.direction=sign;
        auto settings=box(10);
        settings.experimentalImpact=true;
        settings.nx=settings.ny=9;
        settings.nz=3;
        settings.depthM=settings.dx;
        REQUIRE(FluidMaterial::TryCustom(8,1000,0.,settings.material));
        DomainWorld stream;
        REQUIRE(stream.Prepare({{settings,&fan}}));
        const auto initialMomentum=impulse(*stream.AcquireSnapshot()->Find(1));
        const auto frame=accept(stream,.001,input(stream));
        const auto& g=*frame->Find(1);
        const auto endMomentum=impulse(g);
        near(endMomentum.x,initialMomentum.x,1.e-9);
        near(endMomentum.y,initialMomentum.y,1.e-9);
        const int pos=sign>0 ? 3 : 6;
        const double u=g.Face(axis,axis==MacAxis::X ? pos : 4,axis==MacAxis::Y ? pos : 4,0)->speed;
        const double in=(.2+.4)*.001/settings.dx,out=(.4+.7)*.001/settings.dx;
        const double expected=(2*.4+in*.3-out*.525)/(2+in-out);
        near(u,sign*expected,1.e-10);

        // Na šesté stěně se rychlejší voda blíží k pomalejší.
        // U páté ještě omezíme kladný sklon, u šesté je maximum
        // a u sedmé jsou oba rozdíly záporné. Tam už sklon nepřidáme.
        const double ratio=.001/settings.dx;
        const double m6=2.-(.9-.75)*ratio;
        const double u6=.9+ratio*(.75+.9)*(.8-.9)/m6;
        const double u7=.6+ratio*(.9+.6)*(.9-.6)/2.;
        for (int h:{6,7}) {
            const int j=sign>0 ? h : 9-h;
            const double after=g.Face(axis,axis==MacAxis::X ? j : 4,axis==MacAxis::Y ? j : 4,0)->speed;
            near(after,sign*(h==6 ? u6 : u7),1.e-10);
        }
    }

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

double vortex(double mu,double scale=1.,double* transverseSpeed=nullptr)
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
    c.experimentalImpact=scale!=1.;
    c.experimentalYScale=scale;
    REQUIRE(FluidMaterial::TryCustom(8,1000,mu,c.material));
    DomainWorld world;
    REQUIRE(world.Prepare({{c,&seed}}));
    auto state=accept(world,.01,input(world));
    const auto& g=*state->Find(1);
    const double u=g.Face(MacAxis::X,1,0,0)->speed;
    near(g.Face(MacAxis::X,1,1,0)->speed,-u);
    const double v=g.Face(MacAxis::Y,1,1,0)->speed;
    near(g.Face(MacAxis::Y,0,1,0)->speed,-v);
    if (scale==1. || !mu) near(v,u);
    if (transverseSpeed) *transverseSpeed=v;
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

void transverse()
{
    // Dvě plné buňky vedle sebe. Při nulovém konečném toku musí
    // tlakový rozdíl vyrušit fyzickou rychlost s*u na dráze s*dx.
    struct Pair final : VolumeSeed {
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Y && face.areaM2) face.speed=.25;
            return face;
        }
    } pair;
    for (double s:{1.,1.25,1.6,2.}) {
        double v=0;
        const double base=vortex(0,s);
        near(vortex(500,s,&v)/base,1.-2*.5*.01/(.25*s*s));
        near(v/base,1.-2*.5*.01/.25);
        auto c=box(2);
        c.nx=c.nz=1; c.depthM=c.dx;
        c.experimentalImpact=true;
        c.experimentalYScale=s;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&pair}}));
        auto state=accept(world,.01,input(world));
        const auto& g=*state->Find(1);
        near(g.Face(MacAxis::Y,0,1,0)->speed,0.);
        near(g.Cell(0,1,0)->pressurePa-g.Cell(0,0,0)->pressurePa,1000*.25*c.dx*s*s/.01,1.e-7);
        near(g.VolumeM3()*s,.25*s);
        if (s!=1.) {
            reject(world,input(world,VolumeMode::Advection),StepStatus::Unsupported);
            reject(world,input(world,VolumeMode::Dynamics),StepStatus::Unsupported);
        }
        // Příčná šířka nemění hydrostatický tlak na dně.
        c.nz=3; c.depthM=2*c.dx; c.gravity=9.81;
        DomainWorld tank;
        REQUIRE(tank.Prepare(c));
        auto in=input(tank);
        in.walls={{1,MacAxis::Z,0,0,0}};
        const auto rest=accept(tank,.01,in);
        near(rest->Find(1)->Projection().walls[0].pressurePa,9810.,1.e-6);
    }
    auto c=box(2);
    DomainWorld bad;
    c.experimentalYScale=1.5;
    REQUIRE(!bad.Prepare(c));
    c.experimentalImpact=true;
    for (double scale:{0.,.999,2.001,double(NAN),double(INFINITY)}) {
        c.experimentalYScale=scale;
        REQUIRE(!bad.Prepare(c));
    }
}

void guards()
{
    {
        auto config=box(8);
        VolumeBudget oldBudget,newBudget;
        config.experimentalCompact=true;
        REQUIRE(!MacGrid::Estimate(config,newBudget));
        config.experimentalFlight=true;
        config.experimentalCapture=true;
        REQUIRE(!MacGrid::Estimate(config,newBudget));
        config.experimentalDeposition=true;
        config.experimentalCompact=false;
        REQUIRE(!MacGrid::Estimate(config,newBudget));
        config.experimentalCapture=false;
        config.experimentalIsolated=true;
        REQUIRE(!MacGrid::Estimate(config,newBudget));
        config.experimentalIsolated=false;
        REQUIRE(MacGrid::Estimate(config,oldBudget));
        config.experimentalCompact=config.experimentalCapture=true;
        REQUIRE(MacGrid::Estimate(config,newBudget));
        REQUIRE(newBudget.transportBytes==oldBudget.transportBytes+newBudget.cells);
    }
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
    // Sloupec u dna s odvětranou mezerou. Horní smíšená buňka má
    // skutečnou volnou stěnu s gradientem 4, dolní ji nemá. Po eliminaci
    // horního tlaku vychází (4/5 + otevření) p0 = ρ dx U / dt.
    struct VentColumn final : VolumeSeed {
        double bottom=0.;
        bool prior=false;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k==0 ? bottom : k==1 ? .75 : 0.;
            cell.flooded=k==0 && prior;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-.2;
            return face;
        }
    } column;
    for (double dt:{.0005,.001,.002}) for (double fill:{.1,.25,.5,.625})
    for (bool prior:{false,true}) for (bool gas:{false,true}) {
        if (prior && fill<.5) continue;
        auto c=box(10);
        c.experimentalImpact=true;
        c.nx=1; c.ny=1; c.nz=4; c.pressureTolerance=1.e-12;
        if (!gas) c.airBulkPa=0;
        column.bottom=fill;
        column.prior=prior;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&column}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0}};
        const auto state=accept(world,dt,in);
        const auto& g=*state->Find(1);
        const auto& w=g.Projection().walls[0];
        const double opening=prior ? 0. : 2*(1-fill)/fill;
        const double p=1000*c.dx*.2/(dt*(.8+opening));
        const double influx=dt*opening*p/(1000*c.dx);
        near(g.Cell(0,0,0)->pressurePa,p,1.e-6);
        near(g.Cell(0,0,1)->pressurePa,p/5,1.e-6);
        near(g.Cell(0,0,0)->alpha,fill+dt*influx/c.dx,1.e-9);
        near(w.impulsePaS,fill*p*dt,1.e-8);
        near(w.filmImpulsePaS,w.impulsePaS);
        near(w.gasImpulsePaS,0.);
        REQUIRE(!g.Projection().maxPockets);
        near(g.Face(MacAxis::Z,0,0,0)->speed,0.);
    }

    // PLIC plane x + y/2 + z/4 = 0.70 in the central donor. The
    // outgoing slice at z=1 has mean area integral (0.45+s/4)^2 ds / w
    // over s in [0,w]. Even an extremely thin slice must retain this
    // area. A rotation crossing the periodic seam selects the local sweep.
    struct Slice final : VolumeSeed {
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            if (i==1 && j==1 && k==1) cell.alpha=(.343-.008-.091125)/.75;
            if (i==0 && j==1 && k==1) cell.alpha=1.;
            if (i==1 && j==0 && k==1) cell.alpha=.5;
            if (i==1 && j==1 && k==0) cell.alpha=.25;
            return cell;
        }
    } slice;
    for (double width:{4.e-6,4.e-12,4.e-16}) {
        auto c=box(10);
        c.nx=c.ny=c.nz=3;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&slice}}));
        auto in=input(world,VolumeMode::Advection);
        in.motion.angularVelocity.z=1.e-20;
        in.motion.velocity.z=width*c.dx/.001;
        const auto state=accept(world,.001,in);
        const double received=state->Find(1)->Cell(1,1,2)->alpha;
        near(received/width,.45*.45+.45*.25*width+width*width/48.,1.e-10);
    }
    // A sheet penetrating the bottom cell by f*dx with a gas gap below.
    // The projected speed vanishes, p0 dt = rho U (1 + 1/2) dx.
    struct Sheet final : VolumeSeed {
        double fill=0;
        double initialPa=0, speed=.2;
        bool vent=false, flooded=false;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k==0 ? fill : (k==1 ? (vent ? .99 : 1.) : 0.);
            if (!k) {
                cell.gasPa=initialPa;
                cell.flooded=flooded;
            }
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-speed;
            return face;
        }
    } sheet;
    for (double dt:{.001,.002}) for (double fill:{.125,.25,.5,.75,1.}) {
        auto c=box(10);
        c.airBulkPa=0; // control: no compressed gas, only the film estimator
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
    // A closed gap smaller than dx still stores pressure. The projected
    // liquid column has inertial mass per area M=1.5 rho dx. Simultaneous
    // balance gives p=(p_old H + K dt U)/(H + K dt^2/M).
    for (double dt:{.001,.002}) for (double fill:{.1,.125,.5,.9,.99})
    for (double u:{-.02,.2}) for (double prior:{0.,50.}) for (bool enabled:{false,true}) {
        auto c=box(10);
        c.experimentalSpray=enabled;
        c.nx=3; c.ny=2; c.nz=4; c.pressureTolerance=1.e-12;
        sheet.fill=fill; sheet.initialPa=prior; sheet.speed=u;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&sheet}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,1,0,0,.25,.3}};
        const auto initial=world.AcquireSnapshot();
        const auto state=accept(world,dt,in);
        const auto& g=*state->Find(1);
        const auto& sensor=g.Projection().walls[0];
        const double h=(1-fill)*c.dx, m=1.5*1000*c.dx;
        const double p=(prior*h+c.airBulkPa*dt*u)/(h+c.airBulkPa*dt*dt/m);
        const double corrected=u-dt*p/m;
        near(sensor.wetFraction,0.);
        near(sensor.pressurePa,p,1.e-6);
        near(sensor.gasImpulsePaS,p*dt,1.e-8);
        near(sensor.filmImpulsePaS,0.);
        near(sensor.impulsePaS,sensor.gasImpulsePaS);
        near(g.Cell(1,0,0)->gasPa,p,1.e-6);
        near(g.Cell(1,0,0)->alpha,fill+corrected*dt/c.dx,1.e-9);
        near(g.VolumeM3(),initial->Find(1)->VolumeM3());
        near(initial->Find(1)->Cell(1,0,0)->gasPa,prior);
    }
    // The gas row becomes a subcell spring as the 10% threshold is
    // crossed. Do not lose the old pressure or let probe placement affect
    // the liquid. Compare split steps with a single transaction.
    {
        auto c=box(10);
        c.nx=3; c.ny=2; c.nz=4; c.maxDt=.001;
        sheet.fill=.0999; sheet.initialPa=0.; sheet.speed=.2;
        DomainWorld split,batched;
        REQUIRE(split.Prepare({{c,&sheet}}) && batched.Prepare({{c,&sheet}}));
        auto in=input(split);
        in.walls={{1,MacAxis::Z,1,0,0}};
        const auto first=accept(split,.001,in);
        const auto& g=*first->Find(1);
        const auto& gap=*g.Cell(1,0,0);
        REQUIRE(gap.alpha>.1 && gap.gasPa>0);
        near(gap.gasPa,g.Projection().walls[0].pressurePa,1.e-6);
        in.revision=first->revision;
        VolumeTrial discarded;
        REQUIRE(split.TryAdvance(.002,in,discarded));
        discarded.Discard();
        REQUIRE(split.AcquireSnapshot()==first);
        const auto second=accept(split,.002,in);
        const auto both=accept(batched,.002,input(batched));
        const auto& a=*second->Find(1);
        const auto& b=*both->Find(1);
        REQUIRE(a.Cell(1,0,0)->gasPa>gap.gasPa);
        near(a.Cell(1,0,0)->gasPa,a.Projection().walls[0].pressurePa,1.e-6);
        near(a.Projection().walls[0].filmImpulsePaS,0.);
        near(a.Cell(1,0,0)->gasPa,b.Cell(1,0,0)->gasPa);
        near(a.Cell(1,0,0)->alpha,b.Cell(1,0,0)->alpha);
        near(a.Face(MacAxis::Z,1,0,1)->speed,b.Face(MacAxis::Z,1,0,1)->speed);
        REQUIRE(a.Cell(1,0,1)->sealsAir);
        in.revision=second->revision;
        const auto third=accept(split,.003,in);
        REQUIRE(third->Find(1)->Cell(1,0,0)->gasPa>a.Cell(1,0,0)->gasPa);
    }
    // Independent continuous small-amplitude limit for a half-cell gap.
    // Follow compression to near the first pressure maximum.
    {
        auto c=box(10);
        c.nx=3; c.ny=2; c.nz=4; c.pressureTolerance=1.e-12;
        sheet.fill=.5; sheet.initialPa=0.; sheet.speed=.001;
        const double mass=150., t=.011;
        const double omega=std::sqrt(c.airBulkPa/(.05*mass));
        const double pressure=mass*sheet.speed*omega*std::sin(t*omega);
        const double impulse=mass*sheet.speed*(1-std::cos(t*omega));
        double previous=1.;
        for (double dt:{.0005,.00025,.000125}) {
            c.maxDt=dt;
            DomainWorld world;
            REQUIRE(world.Prepare({{c,&sheet}}));
            auto in=input(world);
            in.walls={{1,MacAxis::Z,1,0,0}};
            const auto state=accept(world,t,in);
            const auto& w=state->Find(1)->Projection().walls[0];
            const double error=std::abs(w.pressurePa/pressure-1);
            std::cout<<"gap dt="<<dt<<" p="<<w.pressurePa<<" ref="<<pressure
                     <<" impulse="<<w.impulsePaS<<" ref="<<impulse<<" pressureError="<<error<<"\n";
            REQUIRE(error<previous && error<.08);
            REQUIRE(std::abs(w.impulsePaS/impulse-1)<.08);
            near(w.impulsePaS,w.gasImpulsePaS);
            previous=error;
        }
        REQUIRE(previous<.02);
    }
    // The same impulse must result on either side of a vertical obstacle.
    // A solid cap isolates the wall side. The other end vents upwards.
    struct Pane final : VolumeSeed {
        MacAxis axis=MacAxis::X;
        int sign=1;
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            const int d=1+sign*((axis==MacAxis::X ? i : j)-1);
            if (k && d<2) return {0,0,0};
            cell.alpha=d==0 ? .5 : double(d==1);
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==axis && face.areaM2) face.speed=-sign*.2;
            return face;
        }
    } pane;
    for (auto axis:{MacAxis::X,MacAxis::Y}) for (int sign:{-1,1}) {
        pane.axis=axis; pane.sign=sign;
        auto c=box(10);
        c.nx=3; c.ny=3; c.nz=2;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&pane}}));
        auto in=input(world);
        in.walls={{1,axis,axis==MacAxis::X ? 1-sign : 1,axis==MacAxis::Y ? 1-sign : 1,0,0,0,sign}};
        const auto state=accept(world,.001,in);
        const auto& sensor=state->Find(1)->Projection().walls[0];
        near(sensor.wetFraction,0.);
        near(sensor.pressurePa,.2/(.05/(c.airBulkPa*.001)+.001/150.),1.e-6);
        near(sensor.impulsePaS,sensor.gasImpulsePaS);
    }
    // A path through the overlying sheet vents the same compressed layer.
    sheet.vent=true; sheet.fill=.5; sheet.initialPa=100.; sheet.speed=0;
    {
        auto c=box(10);
        c.nx=3; c.ny=2; c.nz=4;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&sheet}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,1,0,0}};
        const auto state=accept(world,.001,in);
        const auto& g=*state->Find(1);
        REQUIRE(!g.Projection().maxPockets);
        near(g.Cell(1,0,0)->gasPa,0.);
        near(g.Projection().walls[0].pressurePa,0.);
    }
    // Neither a divergence-sized void nor drift in a previously full
    // cell is evidence of a new air layer.
    for (bool flooded:{false,true})
    {
        auto c=box(10);
        c.nx=3; c.ny=2; c.nz=4;
        sheet.vent=false; sheet.initialPa=0.; sheet.speed=.2;
        sheet.flooded=flooded;
        sheet.fill=1-(flooded ? 100. : .5)*c.divergenceTolerance;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&sheet}}));
        const auto state=accept(world,.001,input(world));
        REQUIRE(!state->Find(1)->Projection().maxPockets);
    }
    // A previously full but now partially drained cell must not seal
    // the only vent to the atmosphere. Otherwise compression is spurious.
    struct Passage final : VolumeSeed {
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            if (k==0 && i==0) cell.gasPa=90.;
            if (k==0 && i==1) { cell.alpha=.75; cell.flooded=true; }
            if (k==1 && i<2) cell.alpha=1.;
            return cell;
        }
    } passage;
    {
        auto c=box(10);
        c.nx=3; c.ny=1; c.nz=3;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&passage}}));
        const auto state=accept(world,.001,input(world));
        const auto& g=*state->Find(1);
        REQUIRE(!g.Projection().maxPockets);
        near(g.Cell(0,0,0)->gasPa,0.);
        REQUIRE(g.Cell(0,0,1)->flooded);
    }
    // Pressures in a dry cell and a half-filled neighbour equilibrate in
    // a rigid chamber. Include both gas volumes on subsequent steps too.
    struct Chamber final : VolumeSeed {
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k ? 1. : .5*i;
            if (!k) cell.gasPa=i ? 30. : 90.;
            return cell;
        }
    } chamber;
    {
        auto c=box(10);
        c.nx=2; c.ny=1; c.nz=3;
        c.pressureTolerance=1.e-12;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&chamber}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0},{1,MacAxis::Z,1,0,0},{1,MacAxis::Y,1,0,0}};
        for (int step=1;step<=3;++step) {
            const auto state=accept(world,.001*step,in);
            const auto& g=*state->Find(1);
            REQUIRE(g.Projection().maxPockets==1);
            near(g.Cell(0,0,0)->gasPa,70.,1.e-6);
            near(g.Cell(1,0,0)->gasPa,70.,1.e-6);
            for (int q=0;q<3;++q) {
                const auto& w=g.Projection().walls[q];
                near(w.pressurePa,70.,1.e-6);
                near(w.gasImpulsePaS,(1-w.wetFraction)*.07,1.e-8);
                near(w.filmImpulsePaS,0.,1.e-8);
            }
            near(g.Projection().walls[2].wetFraction,.5,1.e-8);
            in.revision=state->revision;
        }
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

void spray()
{
    // Dvě izolované stopy. Rovina v dolní buňce ji přiřadí k hornímu
    // okraji, ač obě otevřené stěny unášejí vodu dolů.
    struct Drops final : VolumeSeed {
        double upper=.05;
        bool blocked=false;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            if (blocked && k==1) return {0,0,0};
            cell.alpha=k==2 ? .03 : k==3 ? upper : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int k,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2 && (k==2 || k==3)) face.speed=-.2;
            return face;
        }
    } drops;
    for (bool enabled:{false,true}) for (bool connected:{false,true})
    for (bool blocked:{false,true}) for (double dt:{.0005,.001,.002}) {
        auto c=box(10);
        c.nx=1; c.ny=1; c.nz=5; c.gravity=9.81;
        c.experimentalImpact=true; c.experimentalSpray=enabled;
        drops.upper=connected ? .2 : .05;
        drops.blocked=blocked;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&drops}}));
        const auto initial=world.AcquireSnapshot();
        const auto state=accept(world,dt,input(world));
        const auto& g=*state->Find(1);
        const double amount=.03*(.2+dt*c.gravity)*dt/c.dx;
        near(g.Cell(0,0,1)->alpha,enabled && !connected && !blocked ? amount : 0.);
        near(g.VolumeM3(),initial->Find(1)->VolumeM3(),1.e-15);
        near(initial->Find(1)->Cell(0,0,1)->alpha,0.);
    }

    // Čtyři shodné sloupce se společnou cirkulací bez divergence.
    // Průměrná rychlost v každém směru je polovinou rychlosti na
    // vnitřní stěně. Pohyb do strany nemá ovlivnit tlak v kapalině.
    struct Flight final : VolumeSeed {
        double side=0,down=0;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            cell.alpha=k==0 ? .5 : k==1 ? .75 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int,VolumeFace face) const override
        {
            if (face.areaM2) {
                if (a==MacAxis::Z) face.speed=-down;
                if (a==MacAxis::X) face.speed=j ? -side : side;
                if (a==MacAxis::Y) face.speed=i ? side : -side;
            }
            return face;
        }
    } sheet;
    for (double gravity:{0.,9.81}) for (double scale:{1.,1.6})
    for (double side:{0.,-.1,.1,2.}) for (double down:{-.2,.2}) {
        auto c=box(10);
        c.nx=c.ny=2; c.nz=4; c.gravity=gravity; c.pressureTolerance=1.e-12;
        c.experimentalImpact=c.experimentalSpray=true;
        c.experimentalYScale=scale;
        sheet.side=side; sheet.down=down;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&sheet}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0,.25,.25}};
        const double dt=.001;
        const auto state=accept(world,dt,in);
        const auto& g=*state->Find(1);
        const auto& w=g.Projection().walls[0];
        const double p=1000*c.dx*(down+gravity*dt)/(2.8*dt);
        const double speed=2*p*dt/(1000*c.dx);
        const double flight=gravity ? (std::sqrt(speed*speed+1.5*gravity*c.dx)-speed)/gravity
                                    : .75*c.dx/speed;
        const double span=speed>0 ? std::max(0.,1.-.5*std::abs(side)*flight/c.dx) : 0.;
        near(g.Cell(0,0,0)->pressurePa,p,1.e-6);
        near(w.wetFraction,0.);
        near(w.gasImpulsePaS,0.);
        near(w.filmImpulsePaS,.5*p*span*span*dt,1.e-8);
        near(w.impulsePaS,w.filmImpulsePaS);
    }
}

void cut()
{
    // Roh uvnitř buňky, přesná shoda se stěnou i pro celočíselný konec.
    const VolumeObstacle corner{{.25,0,.5},{1.,.75,2.}};
    near(corner.Solid(0,0,0),.75*.75*.5);
    near(corner.Solid(0,0,0,0),0.);
    near(corner.Solid(1,0,0,0),.75*.5);
    near(corner.Solid(0,0,0,1),.75*.5);
    near(corner.Solid(0,1,0,1),0.);
    near(corner.Solid(0,0,1,2),.75*.75);
    near(corner.Solid(0,0,2,2),.75*.75);
    near(corner.Solid(0,0,2),0.);
    // Na každé síti ověřit objem a všechny tři průměty kvádru v metrech.
    for (int n:{20,22,24,26,28,30,32,36,40}) for (int m:{n,std::max(n,32)}) {
        VolumeObstacle cube{{.67*m,0,0},{.83*m,.2*n,.16*m}};
        double solid=0,front=0,top=0,side=0;
        for (int k=0;k<m;++k) for (int j=0;j<n/2;++j) for (int i=0;i<m;++i) {
            const double b=cube.Solid(i,j,k);
            REQUIRE(b>=0 && b<=1);
            solid+=b;
            if (i==int(.75*m)) front+=cube.Solid(i,j,k,0);
            if (j==1) side+=cube.Solid(i,j,k,1);
            if (k==1) top+=cube.Solid(i,j,k,2);
        }
        near(2*solid/(m*m*n),.16*.16*.4);
        near(2*front/(m*n),.16*.4);
        near(side/(m*m),.16*.16);
        near(2*top/(m*n),.16*.4);
    }
    // Dno uvnitř buňky, nad ním dva plné objemy a volná hladina.
    struct Floor final : VolumeSeed {
        double base=0;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            if (k==0) cell.beta=base;
            cell.alpha=k<=2 ? 1. : 0.;
            return cell;
        }
    } floor;
    for (double base:{.1,.2,.44,.88,1.}) {
        auto c=box(10);
        c.nx=c.ny=1; c.nz=5; c.gravity=9.81;
        c.experimentalCuts=c.experimentalImpact=true;
        floor.base=base;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&floor}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0}};
        const auto state=accept(world,.001,in);
        const auto& g=*state->Find(1);
        near(g.VolumeM3(),(.002+.001*base));
        near(g.Projection().walls[0].pressurePa,(2+base)*981.,1.e-6);
    }
    // Rozptýlená voda v přímém kanálu s částečným průřezem.
    struct Strip final : VolumeSeed {
        double open=0;
        VolumeCell Cell(int i,int,int,VolumeCell cell) const override
        {
            cell.beta=open;
            cell.alpha=i==1 ? .04 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::X && face.areaM2) {
                face.speed=.5;
                face.areaM2*=open;
            }
            return face;
        }
    } strip;
    for (double open:{.125,.3,.75,1.}) {
        auto c=box(10);
        c.nx=4; c.ny=c.nz=1; c.experimentalCuts=true;
        strip.open=open;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&strip}}));
        auto in=input(world);
        const auto state=accept(world,.002,in);
        const auto& g=*state->Find(1);
        near(g.Cell(2,0,0)->alpha,.0004);
        near(g.Cell(1,0,0)->alpha,.0396);
        near(g.VolumeM3(),.04*open*.001);
    }
    // Překročení kapacity musí vrátit návrh kratšího kroku beze změny stavu.
    struct Throat final : VolumeSeed {
        VolumeCell Cell(int i,int,int,VolumeCell cell) const override
        {
            if (i==0) { cell.alpha=.04; cell.beta=.01; }
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::X && face.areaM2) face.speed=1.;
            return face;
        }
    } throat;
    auto c=box(10);
    c.nx=2; c.ny=c.nz=1; c.experimentalCuts=true;
    DomainWorld world;
    REQUIRE(world.Prepare({{c,&throat}}));
    const auto before=world.AcquireSnapshot();
    VolumeTrial trial;
    auto status=world.TryAdvance(.002,input(world),trial);
    REQUIRE(status.status==StepStatus::RetrySmallerDt && status.recommendedDt>0 && status.recommendedDt<.002);
    REQUIRE(world.AcquireSnapshot()==before);
    const auto state=accept(world,.0002,input(world));
    near(state->Find(1)->VolumeM3(),.04*.01*.001);
}

void deposition()
{
    struct Cloud final : VolumeSeed {
        double base=0,speed=0;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            if (k==0) cell.beta=base;
            cell.alpha=k==1 ? .04 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-speed;
            return face;
        }
    } cloud;
    for (double dt:{.0005,.001,.002}) for (double base:{.15,.88,1.})
    for (double u:{-.4,0.,.4,1.2}) for (bool enabled:{false,true}) {
        auto c=box(10);
        c.nx=c.ny=1; c.nz=4;
        c.experimentalCuts=c.experimentalSpray=c.experimentalImpact=true;
        c.experimentalDeposition=enabled;
        cloud.base=base; cloud.speed=u;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&cloud}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0},{1,MacAxis::Z,0,0,0}};
        const auto state=accept(world,dt,in);
        const auto& g=*state->Find(1);
        const double flux=.04*std::max(0.,u)*dt/c.dx;
        const double impulse=enabled ? 1000*c.dx*flux*u : 0.;
        near(g.Cell(0,0,0)->alpha,flux/base);
        near(g.Transport().depositedNs,impulse*c.dx*c.dx);
        for (int q=0;q<2;++q) {
            const auto& sensor=g.Projection().walls[q];
            near(sensor.impulsePaS,impulse);
            near(sensor.dropImpulsePaS,impulse);
            near(sensor.pressurePa,impulse/dt,1.e-8);
        }
        if (enabled && u>0) {
            const double v1=g.Face(MacAxis::Z,0,0,1)->speed;
            const double v2=g.Face(MacAxis::Z,0,0,2)->speed;
            // Rozdíl celkové hybnosti ve dvou duálních objemech musí
            // přesně odpovídat impulsu na dně i při více sondách.
            const double lost=1000*c.dx*(.04*u+.5*(.04*v1+(.04-flux)*v2));
            near(lost,impulse,1.e-8);
        }
    }
    // Dva oddělené sloupce, u druhého dno zůstane suché. Čidlo přes
    // společnou hranu nesmí přenést žádnou hybnost do sousedního sloupce.
    struct Split final : VolumeSeed {
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            if (i==0 && k==1) cell.alpha=.04;
            if (k==0) cell.beta=.75;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::X) face.areaM2=0;
            if (a==MacAxis::Z && !i && face.areaM2) face.speed=-.4;
            return face;
        }
    } split;
    auto c=box(10);
    c.nx=2; c.ny=1; c.nz=4; c.experimentalCuts=c.experimentalDeposition=c.experimentalSpray=true;
    DomainWorld world,control;
    REQUIRE(world.Prepare({{c,&split}}) && control.Prepare({{c,&split}}));
    double total=0.;
    for (int j=1;j<=20;++j) {
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0,.25},{1,MacAxis::Z,1,0,0}};
        const auto state=accept(world,j*.001,in);
        const auto other=accept(control,j*.001,input(control));
        const auto& g=*state->Find(1);
        const auto& ref=*other->Find(1);
        const double impulse=g.Transport().depositedNs/(c.dx*c.dx);
        near(g.Projection().walls[0].dropImpulsePaS,.75*impulse);
        near(g.Projection().walls[1].dropImpulsePaS,0.);
        near(g.Transport().depositedNs,ref.Transport().depositedNs);
        total+=impulse;
        double momentum=0.;
        for (int k=0;k<c.nz;++k) {
            near(g.Cell(1,0,k)->alpha,0.);
            const auto& cell=*g.Cell(0,0,k);
            near(cell.alpha,ref.Cell(0,0,k)->alpha);
            for (int h:{k,k+1}) {
                double speed=g.Face(MacAxis::Z,0,0,h)->speed;
                near(speed,ref.Face(MacAxis::Z,0,0,h)->speed);
                momentum+=.5*speed*cell.alpha*cell.beta;
            }
        }
        near(total,1000*c.dx*(.04*.4+momentum),1.e-8);
    }
    REQUIRE(total>0);
}

void drag()
{
    struct Slide final : VolumeSeed {
        double speed=0;
        bool block=false;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            if (block && !k) cell.beta=0;
            cell.alpha=k==int(block) ? .04 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int k,VolumeFace face) const override
        {
            if (a==MacAxis::X && k==int(block) && face.areaM2) face.speed=speed;
            return face;
        }
    } slide;
    for (double dt:{.0005,.002}) for (double u:{-.5,0.,.5})
    for (double scale:{1.,1.6}) for (bool mirror:{false,true}) for (bool block:{false,true}) {
        auto c=box(10);
        c.nx=9; c.ny=1; c.nz=block ? 3 : 1;
        c.experimentalImpact=true;
        c.experimentalYScale=scale;
        c.symmetryLowY=mirror;
        c.boundaryDrag=.003;
        c.obstacleDrag=.1;
        slide.speed=u; slide.block=block;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&slide}}));
        const auto state=accept(world,dt,input(world));
        const double weight=(mirror ? 1. : 2.)*c.boundaryDrag/scale+
                            (block ? c.obstacleDrag : 2.*c.boundaryDrag);
        const double expected=u/(1.+dt*std::abs(u)*weight/c.dx);
        near(state->Find(1)->Face(MacAxis::X,4,0,int(block))->speed,expected);
    }
    for (double invalid:{-.01,1.01,std::numeric_limits<double>::quiet_NaN()}) {
        DomainWorld world;
        auto c=box(5);
        c.obstacleDrag=invalid;
        REQUIRE(!world.Prepare({{c,nullptr}}));
        c.obstacleDrag=0; c.boundaryDrag=invalid;
        REQUIRE(!world.Prepare({{c,nullptr}}));
    }
}

// Souvislý list se svisle pohybuje rychlostí U. Tíže je vypnutá.
// Spodní rozhraní dorazí za h/U, deska dostane na jednotku plochy
// impuls rho H U. Odečty nemají měnit stav řešiče.
void contact(bool balanced=false,bool rimEnabled=false)
{
    struct Layer final : VolumeSeed {
        double beta=1.,fill=.9,speed=.5;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override
        {
            if (!k) cell.beta=beta;
            cell.alpha=k==0 ? fill : k==1 ? 1. : k==2 ? .94 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int k,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-speed;
            if (a!=MacAxis::Z && !k) face.areaM2*=beta;
            return face;
        }
    } layer;
    std::cout.precision(13);
    std::cout<<"bunek_m,krok_s,volna_cast,cas_dosednuti_s,prvni_impuls_s,reference_Pas,impuls_Pas\n";
    for (int density:{20,22,24,26,28,30,32,36,40}) for (double dt:{.002,.001,.0005})
    for (double beta:{1.,.88,.16}) {
        auto c=box(density);
        c.nx=3; c.ny=2; c.nz=5; c.maxDt=dt;
        c.airBulkPa=0.; c.pressureTolerance=1.e-12;
        c.experimentalContact=c.experimentalImpact=c.experimentalCuts=true;
        c.experimentalFlight=c.experimentalMomentum=balanced;
        VolumeBudget budget;
        REQUIRE(!MacGrid::Estimate(c,budget));
        c.experimentalDeposition=true;
        if (rimEnabled) {
            c.experimentalCorners=true;
            c.experimentalRimHeightM=.16;
        }
        layer.beta=beta;
        const double hit=(1-layer.fill)*beta*c.dx/layer.speed;
        const double reference=(layer.fill*beta+1.94)*c.dx*layer.speed*c.material.DensityKgM3();
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&layer}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,1,0,0,.2,.3}};
        const double volume=world.AcquireSnapshot()->Find(1)->VolumeM3();
        const int steps=int(std::ceil(hit/dt))+3;
        double impulse=0,first=0;
        for (int i=1;i<=steps;++i) {
            const double t=dt*i;
            in.revision=world.AcquireSnapshot()->revision;
            const auto state=accept(world,t,in);
            const auto& g=*state->Find(1);
            const auto& w=g.Projection().walls[0];
            near(g.VolumeM3(),volume);
            near(w.dropImpulsePaS,0.);
            near(w.gasImpulsePaS,0.);
            near(w.filmImpulsePaS,0.);
            if (t<hit-1.e-12) {
                near(w.impulsePaS,0.,1.e-8);
                near(w.wetFraction,0.);
                near(g.Cell(1,0,0)->alpha,layer.fill+t*layer.speed/(beta*c.dx),1.e-8);
                near(g.Face(MacAxis::Z,1,0,1)->speed,-layer.speed,1.e-8);
            }
            if (w.impulsePaS>1.e-7 && !first) first=t;
            impulse+=w.impulsePaS;
        }
        std::cout<<density<<','<<dt<<','<<beta<<','<<hit<<','<<first<<','<<reference<<','<<impulse<<'\n';
        REQUIRE(first>=hit-1.e-12 && first<=hit+dt+1.e-12);
        REQUIRE(std::abs(impulse/reference-1)<.01);
        DomainWorld other;
        REQUIRE(other.Prepare({{c,&layer}}));
        auto noProbe=input(other);
        VolumeTrial discard;
        const auto before=other.AcquireSnapshot();
        REQUIRE(other.TryAdvance(steps*dt,noProbe,discard));
        discard.Discard();
        REQUIRE(other.AcquireSnapshot()==before);
        const auto batch=accept(other,steps*dt,noProbe);
        const auto split=world.AcquireSnapshot();
        near(batch->Find(1)->Cell(1,0,0)->alpha,split->Find(1)->Cell(1,0,0)->alpha,1.e-9);
        near(batch->Find(1)->Face(MacAxis::Z,1,0,1)->speed,split->Find(1)->Face(MacAxis::Z,1,0,1)->speed,1.e-9);
    }
    // Po dosednutí ověřit i klidový tlak. V první oříznuté vrstvě
    // nesmí chybět půlka tíhy ani se započítat dvakrát.
    if (balanced) for (double beta:{1.,.88,.16}) {
        auto c=box(32);
        c.nx=3; c.ny=2; c.nz=5; c.gravity=9.81;
        c.experimentalImpact=c.experimentalContact=c.experimentalDeposition=true;
        c.experimentalCuts=c.experimentalFlight=c.experimentalMomentum=true;
        layer.beta=beta; layer.fill=1.; layer.speed=0.;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&layer}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,1,0,0}};
        const auto state=accept(world,.01,in);
        const auto& g=*state->Find(1);
        near(g.Projection().walls[0].pressurePa,c.material.DensityKgM3()*c.gravity*c.dx*(beta+1.94),1.e-6);
        near(g.Face(MacAxis::Z,1,0,1)->speed,0.,1.e-9);
    }
    // Nakloněné spodní rozhraní. Horní plocha se posouvá stejně rychle,
    // a proto je před dotykem přesným řešením prostý posun.
    struct Inclined final : VolumeSeed {
        int axis=0,sign=1;
        double gap(int i,int j) const { return .16+.025*sign*((axis ? j : i)-2); }
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            cell.alpha=k==0 ? 1.-gap(i,j) : k==1 ? 1. : k==2 ? .94 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=-.5;
            return face;
        }
    } slope;
    for (int axis:{0,1}) for (int sign:{-1,1}) for (int density:{20,32,40}) {
        auto c=box(density);
        c.nx=c.ny=c.nz=5; c.airBulkPa=0.; c.maxDt=.0005;
        c.experimentalImpact=c.experimentalContact=c.experimentalDeposition=true;
        c.experimentalFlight=c.experimentalMomentum=balanced;
        slope.axis=axis; slope.sign=sign;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&slope}}));
        auto in=input(world);
        for (int side:{-1,1})
            in.walls.push_back({1,MacAxis::Z,axis ? 2 : 2+side*2*sign,axis ? 2+side*2*sign : 2,0});
        const double hit=(.11-.0125)*c.dx/.5;
        double first=0;
        for (int i=1;i<=40;++i) {
            in.revision=world.AcquireSnapshot()->revision;
            const double t=i*c.maxDt;
            const auto state=accept(world,t,in);
            const auto& w=state->Find(1)->Projection().walls;
            if (t<hit-1.e-12) {
                near(w[0].wetFraction,0.);
                near(w[0].impulsePaS,0.,1.e-8);
                near(w[1].wetFraction,0.);
            }
            if (w[0].wetFraction>1.e-8) {
                first=t;
                near(w[1].wetFraction,0.);
                break;
            }
        }
        REQUIRE(first>=hit-1.e-12 && first<=hit+2*c.maxDt+1.e-12);
    }

    // Stejný sloupec nad uzavřenou kapsou. Proti prvnímu posunu
    // působí jen tlak vzduchu. Ustupující list v odvětrané mezeře
    // nesmí přenášet tah ani náraz.
    layer.fill=.5;
    layer.beta=1.;
    for (bool trapped:{false,true}) for (double speed:{-.02,.2}) {
        auto c=box(10);
        c.nx=3; c.ny=2; c.nz=5;
        c.experimentalContact=c.experimentalImpact=c.experimentalDeposition=true;
        c.experimentalFlight=c.experimentalMomentum=balanced;
        c.pressureTolerance=1.e-12;
        if (!trapped) c.airBulkPa=0;
        layer.speed=speed;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&layer}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,1,0,0}};
        const double dt=.001;
        const auto state=accept(world,dt,in);
        const auto& g=*state->Find(1);
        const auto& w=g.Projection().walls[0];
        // Součet vodní náplně na jednotku plochy bez ohledu na způsob projekce.
        const double m=1000*c.dx*(layer.fill+1.+.94);
        const double p=c.airBulkPa*dt*speed/(.5*c.dx+c.airBulkPa*dt*dt/m);
        near(w.wetFraction,0.);
        near(w.gasImpulsePaS,p*dt,1.e-7);
        near(w.impulsePaS,w.gasImpulsePaS);
        near(w.filmImpulsePaS,0.);
        near(w.dropImpulsePaS,0.);
        near(g.Cell(1,0,0)->alpha,layer.fill+dt*(speed-p*dt/m)/c.dx,1.e-9);
        const double u=-speed+p*dt/m;
        // Při pohybu vzhůru přenos na posunuté síti přimíchá
        // spodní půlbuňku s nulovou rychlostí na pevné stěně.
        const double diluted=u>0 ? u*(1.-u*dt/c.dx/(1.+g.Cell(1,0,0)->alpha)) : u;
        near(g.Face(MacAxis::Z,1,0,1)->speed,diluted,1.e-9);
    }
}

// Stejná výška a tloušťka vrstvy v metrech na všech sítích. Impuls
// porovnáváme s hmotností sloupce krát rychlost, čas s volným letem.
// Zvlášť vypisujeme i dobu prvního impulsu pro kontrolu uvnitř
// desetimilisekundového intervalu používaného u měření MARIN.
void slab(bool balanced=false,bool rimEnabled=false)
{
    struct Flight final: VolumeSeed {
        double base=0,top=0;
        VolumeCell Cell(int,int,int k,VolumeCell cell) const override {
            cell.alpha=std::max(0.,std::min(top,k+1.)-std::max(double(k),base));
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override {
            if (a==MacAxis::Z && face.areaM2) face.speed=-.5;
            return face;
        }
    } layer;
    std::cout.precision(13);
    std::cout<<"bunek_m,krok_s,mezera_m,tloustka_m,cas_s,impuls_Pas,odchylka_pct\n";
    for (double gap:{.025,.075}) for (double depth:{.095,.16})
    for (int density:{20,22,24,26,28,30,32,36,40}) for (double dt:{.002,.001,.0005}) {
        auto c=box(density);
        c.nx=2; c.ny=1; c.nz=14; c.maxDt=dt;
        c.airBulkPa=0.; c.pressureTolerance=1.e-12;
        c.experimentalContact=c.experimentalImpact=c.experimentalDeposition=true;
        c.experimentalFlight=c.experimentalMomentum=balanced;
        if (rimEnabled) {
            c.experimentalCuts=c.experimentalCorners=true;
            c.experimentalRimHeightM=.16;
        }
        layer.base=gap/c.dx;layer.top=(gap+depth)/c.dx;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&layer}}));
        auto in=input(world);
        in.walls={{1,MacAxis::Z,0,0,0}};
        double impulse=0,first=0;
        const double hit=gap/.5;
        for (int i=1;i<=std::lround(hit/dt)+5;++i) {
            in.revision=world.AcquireSnapshot()->revision;
            const auto state=accept(world,i*dt,in);
            const auto& w=state->Find(1)->Projection().walls[0];
            near(w.filmImpulsePaS,0.);
            near(w.gasImpulsePaS,0.);
            near(w.dropImpulsePaS,0.);
            if (w.impulsePaS>1.e-7 && !first) first=i*dt;
            impulse+=w.impulsePaS;
        }
        REQUIRE(first>0 && std::abs(first-hit)<=.01);
        REQUIRE(std::abs(impulse/(depth*500)-1)<=.15);
        if (balanced) REQUIRE(std::abs(impulse/(depth*500)-1)<.03);
        std::cout<<density<<','<<dt<<','<<gap<<','<<depth<<','<<first<<','<<impulse<<','<<100*(impulse/(depth*500)-1)<<'\n';
    }
}

// Sloupec u hrany s nulovou divergencí a bez tíže. Podíl průřezu měníme
// nezávisle na rychlosti, včetně otočení hrany mezi osami X a Y.
void edge()
{
    struct Column final : VolumeSeed {
        int side=0;
        double opening=0,velocity=0,fill=0;
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            if (i==1 && j==1 && (k==2 || k==3)) cell.alpha=fill;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override
        {
            if (a==MacAxis::Z && face.areaM2) face.speed=velocity;
            if (int(a)==side/2 && k<=2 && (a==MacAxis::X ? i : j)==1+side%2)
                face.areaM2*=1.-opening;
            return face;
        }
    } column;
    for (int side=0;side<4;++side) for (double width:{0.,.5,1.})
    for (double speed:{-.75,.75}) for (double alpha:{.04,.25}) for (double scale:{1.,1.5}) {
        auto c=box(10);
        c.nx=c.ny=3; c.nz=6;
        c.experimentalEdgeLoss=c.experimentalImpact=true;
        c.experimentalYScale=scale;
        VolumeBudget budget;
        REQUIRE(!MacGrid::Estimate(c,budget));
        c.experimentalCuts=true;
        column.side=side; column.opening=width; column.velocity=speed; column.fill=alpha;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&column}}));
        const double dt=.001;
        const auto snapshot=accept(world,dt,input(world));
        const auto* grid=snapshot->Find(1);
        const double ratio=width/((side<2 ? 1. : scale)+width);
        const double loss=alpha>=.1 && speed>0 ? .5*ratio*ratio*speed*dt/c.dx : 0.;
        near(grid->Face(MacAxis::Z,1,1,3)->speed,speed/(1.+loss));
        near(grid->Face(MacAxis::Z,1,1,2)->speed,speed);
    }
}

// Samostatně letící voda bez kontaktu se stěnou. Kontrolujeme těžiště
// včetně chvilky, kdy se vrací do roviny vypuštění. Uvnitř hmoty
// sledujeme rychlosti samostatně, aby správná rychlost nemohla zakrýt
// nesprávný tok objemu. Počátek je půl metru od stěn kvůli rozptylu.
// Izolovaná plná buňka kolem svislé hrany. Ostatní buňky jsou
// odvětrané, tlak má jedinou neznámou. Při vstupu otevřenou stranou
// odpovídá změna rychlosti na každé dvojici otvorů stejnému sloupci.
void cornerPressure()
{
    struct Corner final : VolumeSeed {
        VolumeObstacle block;
        int x=0,y=0;
        bool reverse=false;
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            cell.beta=1.-block.Solid(i,j,k);
            cell.alpha=i==x && j==y ? 1. : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override
        {
            face.areaM2*=1.-block.Solid(i,j,k,int(a));
            if (a==MacAxis::X && j==y && i==x+int(!reverse)) face.speed=reverse ? .25 : -.25;
            return face;
        }
    } seed;
    auto c=box(32);
    c.nx=7; c.ny=6; c.nz=1;
    c.experimentalImpact=c.experimentalFlight=c.experimentalCorners=true;
    DomainWorld invalid;
    REQUIRE(!invalid.Prepare({{c,nullptr}}));
    c.experimentalMomentum=true;
    REQUIRE(!invalid.Prepare({{c,nullptr}}));
    c.experimentalCuts=true;
    constexpr double dt=.001;
    for (double width:{.2,.4,.6,.8}) for (double length:{.25,.75})
    for (double scale:{1.,1.6}) for (int sx:{-1,1}) for (int sy:{-1,1}) {
        c.experimentalYScale=scale;
        const int x=seed.x=sx>0 ? 2 : 4, y=seed.y=sy>0 ? 3 : 2;
        seed.reverse=sx<0;
        seed.block={{sx>0 ? 0. : x+1.-length,sy>0 ? 0. : y+1.-width,0.},
                    {sx>0 ? x+length : double(c.nx),sy>0 ? y+width : double(c.ny),1.}};
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&seed}}));
        const auto result=accept(world,dt,input(world));
        const auto& g=*result->Find(1);
        const double ax=2.-width,ay=2.-length;
        const bool inside=std::min(width,length)>.5;
        const double kx=inside ? ax*ax : 2.*(1.+(1.-width)*(1.-width));
        const double ky=inside ? ay*ay : 2.*(1.+(1.-length)*(1.-length));
        const double response=(kx+ky/(scale*scale))/(1.-length*width);
        const double p=c.material.DensityKgM3()*c.dx*.25/(dt*response);
        near(g.Cell(x,y,0)->pressurePa,p,1.e-7);
    }
}

// Deska vody se pohybuje podél částečně zakrytého boku bez tření.
// Při otočení o 90° se musí přepočítat rychlost i průřez.
void rim()
{
    auto c=box(10);
    c.nx=c.ny=8; c.nz=3;
    c.experimentalImpact=c.experimentalSpray=c.experimentalCuts=true;
    c.experimentalDeposition=c.experimentalFlight=c.experimentalMomentum=true;
    VolumeBudget budget;
    c.experimentalRimHeightM=4*c.dx;
    REQUIRE(!MacGrid::Estimate(c,budget));
    c.experimentalContact=true;
    REQUIRE(!MacGrid::Estimate(c,budget));
    c.experimentalCorners=true;
    REQUIRE(MacGrid::Estimate(c,budget));
    for (double invalid:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
        c.experimentalRimHeightM=invalid;
        REQUIRE(!MacGrid::Estimate(c,budget));
    }

    // Jeden plný sloupec u vodorovné hrany. Zbylá voda má volný
    // výtok ve všech směrech. Kontrola přímo z toků šesti stěn.
    struct Lip final : VolumeSeed {
        VolumeObstacle block;
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override {
            cell.beta=1.-block.Solid(i,j,k);
            cell.alpha=i==2 && j==2 && k==2 ? 1. : 0.;
            cell.flooded=cell.alpha==1.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override {
            face.areaM2*=1.-block.Solid(i,j,k,int(a));
            if (a==MacAxis::X && i==3 && j==2 && k==2) face.speed=-.25;
            return face;
        }
    } lip;
    for (double width:{.25,.625,.875}) for (double height:{.25,.625,.875}) {
        auto setup=c;
        setup.nz=6;
        setup.experimentalRimHeightM=(2+height)*c.dx;
        lip.block={{0.,0.,0.},{2.+width,double(setup.ny),2.+height}};
        DomainWorld world;
        REQUIRE(world.Prepare({{setup,&lip}}));
        const auto frame=accept(world,.001,input(world));
        const double beta=1.-width*height, x=1.-height, z=1.-width;
        const double low=width>.5 && height>.5 ? .5*z : .5*beta;
        const double coeff=2.*(1.+x*x)/beta+4.*beta+z*z/low+1./(beta-low);
        near(frame->Find(1)->Cell(2,2,2)->pressurePa,c.material.DensityKgM3()*c.dx*.25/(.001*coeff),1.e-7);
    }

    // Tenká vrstva klouže po obou stranách svislé stěny. Proud
    // je uprostřed rovnoměrný, takže rychlost mění jen odpor stěn.
    struct Film final : VolumeSeed {
        double u=0.;
        VolumeCell Cell(int,int j,int,VolumeCell cell) const override {
            if (j==3) cell.beta=0.;
            else cell.alpha=.04;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int j,int,VolumeFace face) const override {
            if (a==MacAxis::X && j!=3 && face.areaM2) face.speed=u;
            return face;
        }
    } film;
    for (double u:{-.5,.5}) for (double nu:{0.,1.e-6,1.e-4}) for (int layers:{4,5}) {
        auto wall=c;
        wall.nz=1; wall.ny=7;
        wall.experimentalRimHeightM=layers*c.dx;
        wall.boundaryDrag=.003; wall.obstacleDrag=.1;
        REQUIRE(FluidMaterial::TryCustom(8,1000,1000*nu,wall.material));
        film.u=u;
        DomainWorld world;
        REQUIRE(world.Prepare({{wall,&film}}));
        const auto frame=accept(world,.001,input(world));
        const double skin=nu>0. ? .037*std::pow(nu/(std::abs(u)*c.dx),.2) : 0.;
        const double side=layers==5 ? .1 : std::max(.003,skin);
        const double expected=u/(1.+.001*std::abs(u)*(side+.006)/c.dx);
        for (int j:{2,4}) near(frame->Find(1)->Face(MacAxis::X,4,j,0)->speed,expected);
    }

    // Uzavřený vír s nulovou divergencí. Uprostřed se voda pohybuje
    // jen svisle. Spodní a horní vrstva tečou proti sobě. Rozdíl dvou
    // řešení je přesně omezený tok svislé hybnosti přes každou stěnu.
    struct Roll final : VolumeSeed {
        MacAxis axis=MacAxis::X;
        double sign=1;
        double u(int i) const {
            constexpr double profile[]={0.,.1,.25,.5,.6,.55,.3,.1,0.};
            return sign*profile[i];
        }
        double w(int i) const { return u(i)-u(i+1); }
        VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace f) const override {
            const int h=axis==MacAxis::X ? i : j;
            if (a==axis) f.speed=(1-k)*u(h);
            if (a==MacAxis::Z && f.areaM2) f.speed=w(h);
            return f;
        }
    } roll;
    c.depthM=c.nz*c.dx;
    REQUIRE(FluidMaterial::TryCustom(8,1000,0.,c.material));
    constexpr double dt=.001;
    for (auto axis:{MacAxis::X,MacAxis::Y}) for (double sign:{-1.,1.}) {
        roll.axis=axis; roll.sign=sign;
        const auto step=[&](int layers) {
            c.experimentalRimHeightM=layers*c.dx;
            REQUIRE(c.CoarseRim()==(layers==4));
            DomainWorld world;
            REQUIRE(world.Prepare({{c,&roll}}));
            return accept(world,dt,input(world));
        };
        auto base=step(0),coarse=step(4),resolved=step(5);
        for (int k:{1,2}) {
            const auto flux=[&](int h) {
                const double u=k==1 ? roll.u(h) : -roll.u(h);
                const int donor=u>0 ? h-1 : h;
                if (!u || donor<1 || donor>=7) return 0.;
                const double d=roll.w(donor)-roll.w(donor-1),e=roll.w(donor+1)-roll.w(donor);
                return d*e>0 ? .5*std::abs(u)*std::copysign(std::min(std::abs(d),std::abs(e)),d) : 0.;
            };
            double sum=0.,maximum=0.;
            for (int h=0;h<8;++h) {
                const auto w=[&](const VolumeSnapshot& state) {
                    return state->Find(1)->Face(MacAxis::Z,axis==MacAxis::X ? h : 3,axis==MacAxis::Y ? h : 3,k)->speed;
                };
                const double delta=w(coarse)-w(base);
                near(w(resolved),w(base));
                near(delta,.5*dt/c.dx*(flux(h)-flux(h+1)));
                maximum=std::max(maximum,std::abs(delta));
                sum+=delta;
            }
            REQUIRE(maximum>0.);
            near(sum,0.);
        }
    }
}

void sideFlow()
{
    struct Stream final : VolumeSeed {
        MacAxis axis=MacAxis::X;
        double beta=1.,speed=1.;
        VolumeCell Cell(int i,int j,int,VolumeCell cell) const override
        {
            if (axis==MacAxis::Y) std::swap(i,j);
            cell.alpha=i>=3 && i<9 ? 1. : 0.;
            if (!j) cell.beta=beta;
            return cell;
        }
        VolumeFace Face(MacAxis a,int i,int j,int,VolumeFace face) const override
        {
            if (axis==MacAxis::Y) std::swap(i,j);
            if ((a==axis || a==MacAxis::Z) && !j) face.areaM2*=beta;
            if (a==axis && i>=3 && i<=9) face.speed=speed;
            return face;
        }
    } seed;
    struct Monitor final : VolumeStepObserver {
        MacAxis axis=MacAxis::X;
        int calls=0;
        double volume=0;
        void ObserveTransfer(const MacGrid& grid,const VolumeTransfers& flux) override
        {
            ++calls;
            const auto& c=grid.Config();
            near(flux.ThroughM3(axis,-1,0,0),0.);
            near(flux.ThroughM3(axis,c.nx,0,0),0.);
            for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
                const int line=axis==MacAxis::X ? i : j;
                if (line==6) volume+=flux.ThroughM3(axis,i,j,0);
                near(flux.ThroughM3(axis==MacAxis::X ? MacAxis::Y : MacAxis::X,i,j,0),0.);
            }
        }
        void Observe(const MacGrid&,double,double) override {}
    };
    for (auto axis:{MacAxis::X,MacAxis::Y}) for (double beta:{.2,.4,.6,.8,1.})
    for (double scale:{1.,1.6}) for (double u:{-.5,.5}) {
        auto c=box(32);
        c.nx=12; c.ny=4; c.nz=1;
        if (axis==MacAxis::Y) std::swap(c.nx,c.ny);
        c.experimentalCuts=c.experimentalImpact=c.experimentalFlight=c.experimentalMomentum=true;
        c.experimentalYScale=scale;
        c.maxDt=.001;
        seed.axis=axis; seed.beta=beta; seed.speed=axis==MacAxis::X ? u : u/scale;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&seed}}));
        auto in=input(world);
        Monitor monitor;
        monitor.axis=axis;
        in.observer=&monitor;
        const auto result=accept(world,.004,in);
        REQUIRE(monitor.calls>=4);
        const double area=(3.+beta)*c.dx*c.dx*(axis==MacAxis::X ? scale : 1.);
        near(monitor.volume,u*.004*area,1.e-14);
        const auto& grid=*result->Find(1);
        near(grid.Face(axis,axis==MacAxis::X ? 6 : 0,axis==MacAxis::Y ? 6 : 0,0)->speed,seed.speed);
    }
}

void flight(bool enabled=true,bool compact=false)
{
    struct Puff final : VolumeSeed {
        int start=0;
        double fill=0,u=0;
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            cell.alpha=i==start && k==start ? fill : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (face.areaM2) face.speed=a==MacAxis::Z ? 1.5 : a==MacAxis::X ? u : 0.;
            return face;
        }
    } puff;
    for (double fill:{.04,.5,1.}) for (int n:{20,32,40}) {
        auto c=box(n);
        c.nx=n; c.ny=1; c.nz=n;
        c.gravity=9.81;
        c.maxDt=fill==.04 ? .0005 : fill==.5 ? .001 : .002;
        c.experimentalImpact=c.experimentalSpray=c.experimentalCuts=true;
        c.experimentalDeposition=true;
        c.experimentalFlight=enabled;
        c.experimentalCompact=compact;
        c.obstacleDrag=.1;
        puff.start=n/2; puff.fill=fill; puff.u=fill==.5 ? -.6 : .6;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&puff}}));
        double apex=0,previousZ=0,previousX=0,landed=0;
        double errorX=0,errorZ=0,errorU=0,errorW=0;
        for (int tick=1;tick<=31;++tick) {
            const double t=tick*.01;
            auto in=input(world);
            const auto state=accept(world,t,in);
            const auto& g=*state->Find(1);
            double x=0,z=0,u=0,w=0;
            for (int i=0;i<n;++i) for (int k=0;k<n;++k) {
                const double m=g.Cell(i,0,k)->alpha/fill;
                x+=m*(i-puff.start)*c.dx;
                z+=m*(k-puff.start)*c.dx;
                u+=.5*m*(g.Face(MacAxis::X,i,0,k)->speed+g.Face(MacAxis::X,i+1,0,k)->speed);
                w+=.5*m*(g.Face(MacAxis::Z,i,0,k)->speed+g.Face(MacAxis::Z,i,0,k+1)->speed);
            }
            errorX=std::max(errorX,std::abs(x-puff.u*t));
            errorZ=std::max(errorZ,std::abs(z-(1.5-.5*c.gravity*t)*t));
            errorU=std::max(errorU,std::abs(u-puff.u));
            errorW=std::max(errorW,std::abs(w-(1.5-c.gravity*t)));
            apex=std::max(apex,z);
            if (previousZ>0 && z<=0) landed=previousX+(x-previousX)*previousZ/(previousZ-z);
            previousX=x;
            previousZ=z;
        }
        std::cout<<enabled<<','<<n<<','<<fill<<','<<c.maxDt<<','<<errorX<<','<<errorZ<<','
                 <<errorU<<','<<errorW<<','<<apex<<',';
        if (landed) std::cout<<landed;
        std::cout<<'\n';
        if (enabled) {
            REQUIRE(errorX<.002 && errorZ<.004 && errorU<.01 && errorW<.01);
            near(apex,1.5*1.5/(2*c.gravity),.002);
            near(landed,puff.u*3./c.gravity,.003);
        }
    }
}

// Osm buněk v krychli. Na každé ose má právě polovina vody za sebou
// stejně plného dárce. Párová oprava proto odečte polovinu přírůstku
// rozptylu prvního řádu. Těžiště se musí posunout stejně v obou režimech.
void moments()
{
    struct Cube final : VolumeSeed {
        int signs=0;
        double fill=.04;
        double velocity(int a) const { return (signs & (1<<a) ? -1. : 1.)*(a+1)*.25; }
        VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
        {
            if (i>=3 && i<=4 && j>=3 && j<=4 && k>=3 && k<=4) cell.alpha=fill;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int,VolumeFace face) const override
        {
            if (face.areaM2) face.speed=velocity(int(a));
            return face;
        }
    } cube;
    for (cube.signs=0;cube.signs<8;++cube.signs) for (int mode:{0,1,2,3}) {
        cube.fill=mode==3 ? .25 : .04;
        auto c=box(8);
        c.experimentalImpact=c.experimentalSpray=c.experimentalCuts=true;
        c.experimentalDeposition=c.experimentalFlight=true;
        c.experimentalCompact=mode!=0;
        c.experimentalIsolated=mode>=2;
        DomainWorld world;
        REQUIRE(world.Prepare({{c,&cube}}));
        const auto state=accept(world,.01,input(world));
        const auto* grid=state->Find(1);
        REQUIRE(grid->Transport().sweeps==1);
        double mean[3]{},second[3]{};
        for (int k=0;k<8;++k) for (int j=0;j<8;++j) for (int i=0;i<8;++i) {
            const double weight=grid->Cell(i,j,k)->alpha/(8*cube.fill);
            const double x[]={i-3.5,j-3.5,k-3.5};
            for (int a=0;a<3;++a) {
                mean[a]+=weight*x[a];
                second[a]+=weight*x[a]*x[a];
            }
        }
        for (int a=0;a<3;++a) {
            const double delta=cube.velocity(a)*.01/c.dx;
            const double courant=std::abs(delta);
            near(mean[a],delta);
            const bool corrected=mode==1 || mode==2;
            near(second[a]-mean[a]*mean[a],.25+(corrected ? .5 : 1.)*courant*(1.-courant));
        }
    }
}

// Návrat na pevnou plochu. Všech 16 sond pokryje celou šířku dna.
// Čas a místo nárazu vážíme skutečně předanou svislou hybností.
void landing(bool compact=false,bool reverse=false,bool capture=false,bool plate=false,bool isolated=false)
{
    struct Cloud final : VolumeSeed {
        int base=0;
        int start=5;
        double crest=0;
        double velocity=.3;
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            cell.beta=std::clamp(k+1.-crest,0.,1.);
            cell.alpha=k==base && i==start ? .04 : 0.;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int k,VolumeFace face) const override
        {
            if (a!=MacAxis::Z) face.areaM2*=std::clamp(k+1.-crest,0.,1.);
            if (face.areaM2) face.speed=a==MacAxis::Z ? 1.5 : a==MacAxis::X ? velocity : 0.;
            return face;
        }
    } cloud;
    if (reverse) { cloud.start=10; cloud.velocity=-.3; }
    std::cout<<"n,krok_s,casVrh_s,casDopad_s,xVrh_m,xDopad_m,rozptylSigma_m,opakovanaOkna,impulsVrh_Ns,impulsDopad_Ns\n";
    double previous[3]{};
    for (int n:{20,22,24,26,28,30,32,36,40}) {
        if (!plate && n!=20 && n!=32 && n!=40) continue;
        int col=0;
        for (double dt:{.0005,.001,.002}) {
            auto c=box(n);
            c.nx=16; c.ny=1; c.nz=n;
            c.gravity=9.81;
            c.maxDt=dt;
            c.experimentalImpact=c.experimentalSpray=c.experimentalCuts=true;
            c.experimentalDeposition=c.experimentalFlight=true;
            c.experimentalCompact=compact;
            c.experimentalCapture=capture;
            c.experimentalIsolated=isolated;
            cloud.crest=plate ? .16*n : 0.;
            const int floorCell=int(cloud.crest);
            cloud.base=floorCell+n/5;
            DomainWorld world;
            REQUIRE(world.Prepare({{c,&cloud}}));
            double impulse=0,moment=0,time=0,second=0;
            int retries=0;
            for (int tick=1;tick<=65;++tick) {
                auto in=input(world);
                for (int i=0;i<c.nx;++i) in.walls.push_back({1,MacAxis::Z,i,0,floorCell});
                const auto before=world.AcquireSnapshot();
                VolumeTrial trial;
                auto result=world.TryAdvance(.01*tick,in,trial);
                if (result.status==StepStatus::RetrySmallerDt) {
                    REQUIRE(before==world.AcquireSnapshot());
                    ++retries;
                    in.maxSubstep=.5*dt;
                    result=world.TryAdvance(.01*tick,in,trial);
                }
                REQUIRE(result && world.Commit(trial));
                const auto state=world.AcquireSnapshot();
                near(state->Find(1)->MassKg(),before->Find(1)->MassKg(),1.e-10);
                const auto& g=*state->Find(1);
                double sum=0;
                for (int i=0;i<c.nx;++i) {
                    const double amount=g.Projection().walls[i].dropImpulsePaS*c.dx*c.dx;
                    REQUIRE(amount>=0);
                    sum+=amount;
                    moment+=amount*(i-cloud.start)*c.dx;
                    second+=amount*(i-cloud.start)*(i-cloud.start)*c.dx*c.dx;
                }
                near(sum,g.Transport().depositedNs);
                impulse+=sum;
                time+=sum*(tick-.5)*.01;
            }
            const double z0=(cloud.base+.5-cloud.crest)*c.dx;
            const double expected=(1.5+std::sqrt(1.5*1.5+2*c.gravity*z0))/c.gravity;
            REQUIRE(impulse>0);
            const double x=moment/impulse;
            near(time/impulse,expected,.005);
            near(x,cloud.velocity*expected,.005);
            REQUIRE(second/impulse>=x*x);
            const double sigma=std::sqrt(second/impulse-x*x);
            if (!plate && previous[col]) REQUIRE(sigma<previous[col]);
            previous[col++]=sigma;
            const double expectedNs=world.AcquireSnapshot()->Find(1)->MassKg()*(c.gravity*expected-1.5);
            std::cout<<n<<','<<dt<<','<<expected<<','<<time/impulse<<','<<cloud.velocity*expected<<','<<x<<','
                     <<sigma<<','<<retries<<','<<expectedNs<<','<<impulse<<'\n';
            if (compact) REQUIRE(sigma<1.15*c.dx);
            if (capture) {
                near(impulse/expectedNs,1.,.02);
                near(x,cloud.velocity*expected,.001);
            }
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
    else if (group=="Transverse") transverse();
    else if (group=="Spray") spray();
    else if (group=="Cut") cut();
    else if (group=="Deposition") deposition();
    else if (group=="Drag") drag();
    else if (group=="Edge") edge();
    else if (group=="Contact") contact();
    else if (group=="Slab") slab();
    else if (group=="SheetContact") contact(true);
    else if (group=="SheetSlab") slab(true);
    else if (group=="Flight") flight();
    else if (group=="Sheet") sheet(true);
    else if (group=="Sheet3D") sheet3D();
    else if (group=="SideFlow") { sideFlow(); cornerPressure(); }
    else if (group=="Rim") rim();
    else if (group=="RimContact") contact(true,true);
    else if (group=="RimSlab") slab(true,true);
    else if (group=="SheetBefore") sheet(false);
    else if (group=="Landing") landing();
    else if (group=="Compact") landing(true);
    else if (group=="Capture") landing(true,false,true);
    else if (group=="CaptureReverse") landing(true,true,true);
    else if (group=="Plate") landing(true,false,true,true);
    else if (group=="PlateReverse") landing(true,true,true,true);
    else if (group=="Isolated") landing(true,false,true,true,true);
    else if (group=="CompactFlight") { moments(); flight(true,true); }
    else if (group=="FlightReport") {
        std::cout<<"let,n,alfa,krok_s,chybaX_m,chybaZ_m,chybaU_m_s,chybaW_m_s,vrchol_m,navratX_m\n";
        flight();
        flight(false);
    }
    else return 2;
    return 0;
}
