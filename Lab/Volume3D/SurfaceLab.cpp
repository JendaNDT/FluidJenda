#include "FluidJenda/Volume3D.h"
#include "FluidJenda/Particles.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;

using Section=std::array<double,10>;
using ProbeSet=std::array<WallReading,ProjectionStats::MaxProbes>;
// Kontrolní objem tvoří sloupce celé nad horní stěnou. Směrem od
// zásobníku postupuje čelo v záporném X. Zrcadlíme druhou půlku.
struct Balance {
    double before=0,after=0,front=0,rear=0,out=0,back=0,sideNs=0;
};
double inventory(const MacGrid& grid,int first,int last,int rows,int level)
{
    const auto& c=grid.Config();
    double water=0;
    for (int k=level;k<c.nz;++k) for (int j=0;j<rows;++j) for (int i=first;i<last;++i) {
        const auto& cell=*grid.Cell(i,j,k);
        water+=cell.alpha*cell.beta;
    }
    return 2.*water*c.dx*c.dx*c.dx*c.experimentalYScale;
}
struct Reading {
    double h1=0,h2=0,volume=0,peak=0,residual=0,maxGas=0;
    std::size_t pockets=0;
    double raw1=0,raw7=0,trace=0,base=0;
    int gap=-1;
    Section cut{};
};

struct Slice {
    double start=0,end=0;
    Reading state;
    ProbeSet walls{};
    Balance flux;
};

// Pro jeden pokus ukládáme jen měřené veličiny. Při půlení neúspěšného
// pokusu se rozpracovaný konec smaže, už přijatá část bloku zůstane.
struct Recorder final : VolumeStepObserver {
    const VolumeInputs& in;
    bool track;
    std::vector<Slice> slices;
    ProbeSet previous{};
    int first=0,last=0,rows=0;
    double shift=0;
    double phase=0;
    Balance pending;
    bool measured=false;
    void ObserveTransfer(const MacGrid& grid,const VolumeTransfers& flux) override
    {
        if (!rows) return;
        const auto& c=grid.Config();
        pending={};
        const int level=in.walls[1].k;
        pending.before=inventory(grid,first,last,rows,level);
        for (int k=level;k<c.nz;++k) {
            for (int j=0;j<rows;++j) {
                pending.front-=2.*flux.ThroughM3(MacAxis::X,last,j,k);
                pending.rear-=2.*flux.ThroughM3(MacAxis::X,first,j,k);
            }
            for (int i=first;i<last;++i) {
                const double amount=2.*flux.ThroughM3(MacAxis::Y,i,rows,k);
                pending.out+=std::max(0.,amount);
                pending.back+=std::max(0.,-amount);
                pending.sideNs+=std::max(0.,amount)*grid.Face(MacAxis::Y,i,rows,k)->speed*
                                c.experimentalYScale*c.material.DensityKgM3();
            }
        }
        measured=true;
    }
    bool balance(double t,const WallReading* walls) const
    {
        Balance b;
        double error=0;
        for (const auto& step:slices) {
            const auto& s=step.flux;
            if (!std::isfinite(s.after)) return false;
            b.front+=s.front;
            b.rear+=s.rear;
            b.out+=s.out;
            b.back+=s.back;
            b.sideNs+=s.sideNs;
            error=std::max(error,std::abs(s.after-s.before-s.front+s.rear+s.out-s.back));
            // Příspěvek ve stejném podkroku jako smáčení. Seskupení podle
            // posledního vzorku v bloku by přisoudilo celý náraz jedné fázi.
            const auto& w=step.walls[1];
            std::cerr<<"smaceni,"<<step.start<<','<<step.end<<','<<w.wetFraction
                     <<','<<w.impulsePaS<<','<<w.unweightedImpulsePaS<<'\n';
        }
        std::cerr<<"bok,"<<t<<','<<(slices.empty() ? 0. : slices.back().flux.after)
                 <<','<<b.front<<','<<b.rear<<','<<b.out<<','<<b.back<<','<<b.sideNs<<','<<error;
        for (int j=0;j<rows;++j) std::cerr<<','<<walls[5+j].impulsePaS;
        std::cerr<<'\n';
        return error<1.e-11;
    }
    explicit Recorder(const VolumeInputs& inputs,bool trace):in(inputs),track(trace) {}
    Reading read(const MacGrid& grid) const;
    void Observe(const MacGrid& grid,double start,double end) override;
};

void addImpulse(WallReading& to,const WallReading& part,double weight)
{
    to.impulsePaS+=weight*part.impulsePaS;
    to.unweightedImpulsePaS+=weight*part.unweightedImpulsePaS;
    to.gasImpulsePaS+=weight*part.gasImpulsePaS;
    to.filmImpulsePaS+=weight*part.filmImpulsePaS;
    to.dropImpulsePaS+=weight*part.dropImpulsePaS;
}

struct Run {
    Recorder* recorder=nullptr;
    WallReading walls[ProjectionStats::MaxProbes]{};
    std::size_t pockets=0;
    double maxGas=0,gasImpulse=0,filmImpulse=0;
    DomainWorld world{std::size_t(2)<<30};
    std::size_t retries=0,steps=0,limited=0;
    double maxError=0,roundoff=0,minDt=1,maxDt=0,maxResidual=0,peak=0;
    bool advance(double end,VolumeInputs& inputs,int depth=0)
    {
        if (!depth) for (auto& wall:walls) wall={};
        const auto base=world.AcquireSnapshot();
        inputs.revision=base->revision;
        const auto mark=recorder ? recorder->slices.size() : 0;
        if (recorder) { recorder->previous={}; recorder->measured=false; }
        VolumeTrial trial;
        const auto result=world.TryAdvance(end,inputs,trial);
        if (!result) {
            if (recorder) recorder->slices.resize(mark);
            if (!retries) std::cerr<<"first_retry="<<result.reason<<" at "<<base->time<<"\n";
            ++retries;
            if (result.status==StepStatus::RetrySmallerDt && depth<12) {
                const double mid=.5*(end+base->time);
                return advance(mid,inputs,depth+1) && advance(end,inputs,depth+1);
            }
            std::cerr<<"t="<<base->time<<" end="<<end<<" "<<result.reason
                     <<" idx="<<result.index<<" residual="<<result.residual<<" dt="<<result.recommendedDt<<"\n";
            return false;
        }
        double t=base->time;
        for (double stop:trial.Ends()) {
            minDt=std::min(minDt,stop-t);
            maxDt=std::max(maxDt,stop-t);
            ++steps;
            t=stop;
        }
        if (!world.Commit(trial)) return false;
        inputs.gates.clear();
        const auto& g=*world.AcquireSnapshot()->Find(1);
        pockets=std::max(pockets,g.Projection().maxPockets);
        maxGas=std::max(maxGas,g.Projection().maxAbsGasPa);
        gasImpulse+=g.Projection().walls[1].gasImpulsePaS;
        filmImpulse+=g.Projection().walls[1].filmImpulsePaS;
        for (std::size_t q=0;q<inputs.walls.size();++q) {
            const auto& w=g.Projection().walls[q];
            addImpulse(walls[q],w,1.);
            walls[q].wetFraction=w.wetFraction;
            walls[q].pressurePa=w.pressurePa;
            walls[q].peakPa=std::max(walls[q].peakPa,w.peakPa);
        }
        const auto& info=g.Transport();
        maxError=std::max(maxError,info.maxVolumeErrorM3);
        roundoff+=info.roundoffM3;
        limited+=info.limited;
        maxResidual=std::max(maxResidual,g.Projection().residual);
        peak=std::max(peak,g.Projection().peakSpeed);
        return info.minAlpha>=0 && info.maxAlpha<=1;
    }
    void report(double scale=1.) const
    {
        std::cerr<<std::setprecision(12)<<"steps="<<steps<<" retries="<<retries<<" minDt="<<minDt
                 <<" maxDt="<<maxDt<<" limited="<<limited<<" roundoff_m3="<<roundoff*scale
                 <<" worstStep_m3="<<maxError*scale<<" residual="<<maxResidual<<" peak="<<peak
                 <<" maxPockets="<<pockets<<" maxGasPa="<<maxGas
                 <<" gas7_Pa_s="<<gasImpulse<<" film7_Pa_s="<<filmImpulse<<"\n";
    }
};

VolumeConfig box(int n,int nx,int ny,int nz,int hz)
{
    VolumeConfig c;
    c.id=1; c.dx=1./n; c.nx=nx; c.ny=ny; c.nz=nz;
    c.maxDt=1./hz;
    c.maxBytes=512u<<20;
    c.pressureTolerance=5e-8;
    c.experimentalImpact=true; // Laboratoř v68 včetně syntetických kontrol.
    return c;
}

struct Channel final : VolumeSeed {
    bool marin=false,cut=false;
    int halfEnd=0;
    double span(int j) const { return halfEnd && (!j || j==halfEnd) ? .5 : 1.; }
    VolumeObstacle obstacle;
    double lengthCells=0;
    double width(int i) const { return lengthCells ? std::clamp(lengthCells-i,0.,1.) : 1.; }
    int plane=0;
    double dx=0,dy=0;
    VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
    {
        const double x=(i+.5)*dx,y=(j+.5)*dy,z=(k+.5)*dx;
        if (cut) cell.beta=width(i)*span(j)-obstacle.Solid(i,j,k);
        else if (marin && x>=.67 && x<.83 && y<.2 && z<.16) return {0,0,0};
        const bool reservoir=marin ? i>=plane : i<plane;
        if (reservoir) cell.alpha=std::clamp((marin ? .55 : .5)/dx-k,0.,1.);
        return cell;
    }
    VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override
    {
        if (cut) face.areaM2*=(a==MacAxis::Y ? 1. : span(j))-obstacle.Solid(i,j,k,int(a));
        if (lengthCells && a!=MacAxis::X) face.areaM2*=width(i);
        if (!halfEnd && a==MacAxis::X && i==plane) face.areaM2=0;
        return face;
    }
};

double height(const MacGrid& grid,double x)
{
    const auto& c=grid.Config();
    const double position=x/c.dx-.5;
    const int i=int(position);
    double sum=0;
    for (int k=0;k<c.nz;++k)
        sum+=grid.Cell(i,0,k)->alpha*(1-(position-i))+grid.Cell(i+1,0,k)->alpha*(position-i);
    return sum*c.dx;
}

double pressure(const MacGrid& grid,double x,double y,double z,int axis)
{
    const auto& c=grid.Config();
    int i=int(x/c.dx),j=int(std::abs(y)/c.dx),k=int(z/c.dx);
    while (const auto* cell=grid.Cell(i,j,k)) {
        if (cell->beta) return cell->pressurePa;
        if (axis==0) ++i; else ++k;
    }
    return 0;
}

// Řez v rovině čidel. Zapisujeme polohu rozlišené vody, ne dráhu
// jednotlivé částice. Sestup přes rovinu nad hranou ještě není kontakt.
Section section(const MacGrid& grid,const VolumeInputs& in,double offset)
{
    const auto& c=grid.Config();
    const auto& p=in.walls[1];
    const int level=p.k+1;
    const auto centre=[&](int i) { return (i+.5)*c.dx; };
    double peak=0,peakX=0,up=0,upX=0,upZ=0,down=0,downX=0;
    double bottom=0,bottomU=0,bottomW=0;
    for (int i=0;i<c.nx;++i) {
        const double x=centre(i);
        if (x<.5+offset || x>.95+offset) continue;
        const auto u=[&](int k) {
            return .5*(grid.Face(MacAxis::X,i,p.j,k)->speed+grid.Face(MacAxis::X,i+1,p.j,k)->speed);
        };
        for (int k=p.k;k<c.nz;++k) {
            const auto* cell=grid.Cell(i,p.j,k);
            if (cell->alpha<.1) continue;
            if (centre(k)>peak) { peak=centre(k); peakX=x; }
            if (i==p.i && !bottom) {
                bottom=centre(k);
                bottomU=u(k);
                bottomW=.5*(grid.Face(MacAxis::Z,i,p.j,k)->speed+grid.Face(MacAxis::Z,i,p.j,k+1)->speed);
            }
        }
        const auto& face=*grid.Face(MacAxis::Z,i,p.j,level);
        const double w=face.speed;
        const int from=w>0 ? level-1 : level;
        const double flux=w*grid.Cell(i,p.j,from)->alpha*face.areaM2/c.dx;
        if (flux>0 && x>=.75+offset) {
            up+=flux;
            upX+=flux*u(from);
            upZ+=flux*w;
        }
        if (flux<0 && x<=.83+offset) {
            down-=flux;
            downX-=flux*x;
        }
    }
    return {peakX,peak,up,up ? upX/up : 0.,up ? upZ/up : 0.,bottom,bottomU,bottomW,
            down,down ? downX/down : 0.};
}

Reading Recorder::read(const MacGrid& grid) const
{
    const auto& c=grid.Config();
    const auto& p=in.walls[1];
    Reading r;
    r.h1=height(grid,1.);
    r.h2=height(grid,2.66);
    r.volume=grid.VolumeM3();
    r.peak=grid.Projection().peakSpeed;
    r.residual=grid.Projection().residual;
    r.pockets=grid.Projection().maxPockets;
    r.maxGas=grid.Projection().maxAbsGasPa;
    const double y=.026/c.experimentalYScale+phase*c.dx;
    r.raw1=pressure(grid,.831+shift,-y,.025,0);
    r.raw7=pressure(grid,.733+shift,y,.165,2);
    r.base=grid.Cell(p.i,p.j,p.k)->alpha;
    for (int k=p.k;k<c.nz;++k) {
        const auto* cell=grid.Cell(p.i,p.j,k);
        if (cell->alpha>=.1) { r.gap=k-p.k; break; }
        r.trace+=cell->alpha*c.dx*cell->beta;
    }
    if (track) r.cut=section(grid,in,shift);
    return r;
}

void Recorder::Observe(const MacGrid& grid,double start,double end)
{
    auto& part=slices.emplace_back();
    if (rows) {
        part.flux=pending;
        part.flux.after=measured ? inventory(grid,first,last,rows,in.walls[1].k) : NAN;
        measured=false;
    }
    part.start=start;
    part.end=end;
    if (!rows) part.state=read(grid);
    for (std::size_t q=0;q<in.walls.size();++q) {
        const auto& w=grid.Projection().walls[q];
        part.walls[q]=w;
        addImpulse(part.walls[q],previous[q],-1.);
        previous[q]=w;
    }
}

// Okamžitá geometrie pochází z posledního dokončeného podkroku.
// Tlak je konstantní v podkroku. Integrály dělíme podle překryvu
// časových úseků, takže ani dlouhý podkrok nezapočítáme dvakrát.
struct Monitor {
    Reading current;
    std::size_t pockets=0;
    double maxGas=0;
    bool spray,deposit,track;
    double factor;
    void write(double t,const WallReading* w) const
    {
        const auto& r=current;
        std::cout<<t<<','<<r.h1<<','<<r.h2<<','<<w[0].pressurePa<<','<<w[1].pressurePa<<','<<factor*r.volume
                 <<','<<r.peak<<','<<r.residual<<','<<w[0].impulsePaS<<','<<w[1].impulsePaS
                 <<','<<w[0].peakPa<<','<<w[1].peakPa<<','<<r.raw1<<','<<r.raw7
                 <<','<<w[0].wetFraction<<','<<w[1].wetFraction
                 <<','<<w[0].unweightedImpulsePaS<<','<<w[1].unweightedImpulsePaS
                 <<','<<w[0].gasImpulsePaS<<','<<w[1].gasImpulsePaS
                 <<','<<w[0].filmImpulsePaS<<','<<w[1].filmImpulsePaS
                 <<','<<pockets<<','<<maxGas;
        if (spray) std::cout<<','<<r.gap<<','<<r.trace<<','<<r.base;
        if (deposit) std::cout<<','<<w[1].dropImpulsePaS;
        if (track) {
            std::cerr<<"rez,"<<t;
            for (double value:r.cut) std::cerr<<','<<value;
            for (int idx:{2,3,1,4}) std::cerr<<','<<w[idx].impulsePaS<<','<<w[idx].wetFraction;
            std::cerr<<'\n';
        }
        std::cout<<'\n';
    }
    void detail(const Recorder& recorder,int block)
    {
        for (int tick=10*block-9;tick<=10*block;++tick) {
            const double lo=(tick-1)/1000.,hi=tick/1000.;
            ProbeSet bins{};
            for (const auto& step:recorder.slices) {
                const double overlap=std::min(hi,step.end)-std::max(lo,step.start);
                if (overlap<=0) continue;
                if (step.end<=hi) {
                    current=step.state;
                    pockets=std::max(pockets,current.pockets);
                    maxGas=std::max(maxGas,current.maxGas);
                }
                for (std::size_t q=0;q<recorder.in.walls.size();++q) {
                    auto& dst=bins[q];
                    const auto& w=step.walls[q];
                    addImpulse(dst,w,overlap/(step.end-step.start));
                    dst.peakPa=std::max(dst.peakPa,w.pressurePa);
                    dst.pressurePa=w.pressurePa;
                    dst.wetFraction=w.wetFraction;
                }
            }
            write(hi,bins.data());
        }
    }
};

// Řez přijatým stavem. Rozlišenou větev vážeme přes otevřené stěny
// k vodě na dně zásobníku. Stopu kapek vedeme zvlášť. Jde o odhad
// z okamžité rychlosti a náplně dárce, nikoli o skutečný tok VOF za krok.
void branch(const MacGrid& grid,const VolumeInputs& in,double t)
{
    const auto& c=grid.Config();
    const int plane=c.nx*c.ny;
    std::vector<unsigned char> seen(std::size_t(plane)*c.nz);
    std::vector<int> queue;
    const auto visit=[&](int i,int j,int k) {
        const int id=k*plane+j*c.nx+i;
        if (!seen[id] && grid.Cell(i,j,k)->alpha>=.1) {
            seen[id]=1;
            queue.push_back(id);
        }
    };
    for (int j=0;j<c.ny;++j) for (int i=int(2./c.dx);i<c.nx;++i) visit(i,j,0);
    for (std::size_t m=0;m<queue.size();++m) {
        const int id=queue[m],i=id%c.nx,j=id/c.nx%c.ny,k=id/plane;
        for (int a=0;a<3;++a) for (int dir:{-1,1}) {
            const int x=(a==0),y=(a==1),z=(a==2);
            if (grid.Face(MacAxis(a),i+(dir>0)*x,j+(dir>0)*y,k+(dir>0)*z)->areaM2)
                visit(i+dir*x,j+dir*y,k+dir*z);
        }
    }
    const auto& p=in.walls[1];
    const int level=p.k+1;
    const double scale=2*c.experimentalYScale;
    std::cerr<<"list,"<<t<<','<<level*c.dx;
    for (double x:{.83,.733}) {
        const int i=int(std::lround(x/c.dx));
        double q=0,z=0,u=0,w=0,other=0;
        for (int j=0;j<c.ny && j*c.dx*c.experimentalYScale<.2;++j) {
            const double span=std::clamp(.2/(c.dx*c.experimentalYScale)-j,0.,1.);
            for (int k=level;k<c.nz;++k) {
                const auto& face=*grid.Face(MacAxis::X,i,j,k);
                if (face.speed>=0) continue;
                const double flux=-face.speed*face.areaM2*grid.Cell(i,j,k)->alpha*scale*span;
                if (!seen[k*plane+j*c.nx+i]) { other+=flux; continue; }
                q+=flux;
                u+=flux*face.speed;
                w+=flux*.5*(grid.Face(MacAxis::Z,i,j,k)->speed+grid.Face(MacAxis::Z,i,j,k+1)->speed);
                z+=flux*(k+.5)*c.dx;
            }
        }
        std::cerr<<','<<i*c.dx<<','<<q<<','<<z<<','<<u<<','<<w<<','<<other;
    }
    double down=0,downX=0,downW=0,other=0;
    for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
        const double span=std::clamp(.2/(c.dx*c.experimentalYScale)-j,0.,1.);
        const double lo=std::max(.67,i*c.dx),hi=std::min(.83,(i+1)*c.dx);
        if (hi<=lo || !span) continue;
        const auto& face=*grid.Face(MacAxis::Z,i,j,level);
        if (face.speed>=0) continue;
        const double q=-face.speed*face.areaM2*grid.Cell(i,j,level)->alpha*scale*span*(hi-lo)/c.dx;
        if (!seen[level*plane+j*c.nx+i]) { other+=q; continue; }
        down+=q;
        downX+=q*.5*(lo+hi);
        downW+=q*face.speed;
    }
    std::cerr<<','<<down<<','<<downX<<','<<downW<<','<<other<<'\n';
}

struct Features {
    bool refine=false,spray=false,cut=false,deposit=false,track=false,plume=false,flight=false;
    bool compact=false,exact=false,capture=false,isolated=false,edge=false,contact=false,momentum=false;
    bool branches=false,sides=false,corners=false,rim=false;
};

bool channel(int n,int hz,int samples,bool marin,bool full,int rate,bool vent,const Features& options,
             double shift=0.,bool half=false)
{
    const auto& [refine,spray,cut,deposit,track,plume,flight,compact,exact,capture,isolated,edge,contact,momentum,
                 branches,sides,corners,rim]=options;
    if (n%2) return false;
    // Alespoň pět buněk přes průřez překážky v rovině proudu.
    // Příčný krok i počet buněk napříč polovinou nádrže zůstávají.
    const int across=n;
    constexpr double obstacleHeight=.16;
    if (refine) n=std::max(n,int(std::ceil(5./obstacleHeight)));
    Channel seed;
    seed.dx=1./n; seed.dy=1./across; seed.marin=marin;
    seed.cut=cut;
    const double rearX=.67+shift,frontX=.83+shift,probeX=.733+shift;
    const double phase=half ? .5 : 0.;
    seed.obstacle={{rearX*n,phase,0},{frontX*n,.2*across+phase,obstacleHeight*n}};
    if (shift) std::cerr<<"posun_m="<<shift<<" ";
    seed.plane=marin ? 2*n : n;
    // The empty headspace above z=1 prevents a rigid lid at the open rim.
    if (exact) seed.lengthCells=3.22*n;
    auto c=box(n,exact ? int(std::ceil(seed.lengthCells)) : marin ? int(std::round(3.22*n)) : 4*n,marin || full ? across/2 : 1,
               marin ? n+n/4 : n,hz);
    if (half) {
        // Půl buňky na obou koncích zachová šířku, rovinu symetrie
        // i souřadnice všech stěn. Stavidlo má být v čase 0 plně
        // otevřené, proto ho v krajních řezech zadáme rovnou otevřené.
        seed.halfEnd=c.ny++;
        std::cerr<<"faze_y=0.5 ";
    }
    c.experimentalSpray=spray;
    c.experimentalCuts=cut;
    c.experimentalDeposition=deposit;
    c.experimentalYScale=double(n)/across;
    c.experimentalCompact=compact;
    c.experimentalCapture=capture;
    c.experimentalIsolated=isolated;
    c.experimentalEdgeLoss=edge;
    c.experimentalContact=contact;
    c.experimentalMomentum=momentum;
    c.experimentalCorners=corners;
    if (rim) {
        c.experimentalRimHeightM=obstacleHeight;
        std::cerr<<"rim=1 coarse_rim="<<int(c.CoarseRim())<<" ";
    }
    if (corners) std::cerr<<"corners=1 ";
    if (momentum) std::cerr<<"momentum=1 ";
    if (contact) std::cerr<<"contact=1 ";
    if (edge) std::cerr<<"edge=1 ";
    if (isolated) std::cerr<<"isolated=1 ";
    if (capture) std::cerr<<"capture=1 ";
    if (compact) std::cerr<<"compact=1 ";
    if (flight) {
        c.experimentalFlight=true;
        std::cerr<<"flight=1 ";
    }
    if (plume) {
        c.boundaryDrag=0.003;
        c.obstacleDrag=0.1;
        c.symmetryLowY=true;
        std::cerr<<"plume=1 boundaryDrag="<<c.boundaryDrag<<" obstacleDrag="<<c.obstacleDrag<<" ";
    }
    if (vent) c.airBulkPa=0;
    Run run;
    if (!run.world.Prepare({{c,&seed}})) return false;
    VolumeInputs in;
    in.mode=VolumeMode::FreeSurface;
    if (!half) in.gates={{1,seed.plane,c.nz}};
    if (marin) {
        const auto& g=*run.world.AcquireSnapshot()->Find(1);
        int front=0,top=0;
        while (front<c.nx && g.Cell(front,0,0)->beta) ++front;
        if (front==c.nx) return false;
        while (top<c.nz && !g.Cell(front,0,top)->beta) ++top;
        while (front<c.nx && !g.Cell(front,0,0)->beta) ++front;
        double solid=0;
        if (cut) {
            for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i)
                solid+=seed.width(i)*seed.span(j)-g.Cell(i,j,k)->beta;
            solid*=2*seed.dx*seed.dx*seed.dy;
            if (std::abs(solid-.16*.16*.4)>1.e-12) return false;
            std::cerr<<std::setprecision(12)<<"cut=1 solid_m3="<<solid<<" ";
        }
        if (deposit) std::cerr<<"deposit=1 ";
        std::cerr<<std::setprecision(12)<<"grid="<<c.nx<<"x"<<c.ny<<"x"<<c.nz
                 <<" cells_per_m="<<n<<","<<across<<","<<n<<" crest_m="<<(cut ? .16 : top*c.dx)
                 <<" front_m="<<(cut ? frontX : front*c.dx)<<" layers="<<top<<(spray ? " spray=1" : "")<<"\n";
        const double probeY=.026*across+phase;
        const int j=int(probeY), z=int(.025*n), x=int(probeX*n);
        in.walls={{1,MacAxis::X,front,j,z,probeY-j-.5,.025*n-z-.5},
                  {1,MacAxis::Z,x,j,top,probeX*n-x-.5,probeY-j-.5}};
        if (track) {
            // P5 a P8 mohou zasáhnout roh. V krajní buňce chybí uzavřená
            // dolní stěna, proto uvádíme i souřadnice dostupných sond.
            const int first=int(std::ceil(rearX*n)),last=int(std::floor(frontX*n))-1;
            if (last<first) return false;
            std::cerr<<"section_z="<<(top+1)*c.dx<<" section_y="<<(j+.5-phase)/across<<" probes_x=";
            for (double pos:{.806+shift,.769+shift,.696+shift}) {
                const int i=std::clamp(int(pos*n),first,last);
                const double offset=i==int(pos*n) ? pos*n-i-.5 : 0.;
                in.walls.push_back({1,MacAxis::Z,i,j,top,offset,probeY-j-.5});
                std::cerr<<(i+.5+offset)*c.dx<<',';
            }
            std::cerr<<"\n";
        }
    }
    const double factor=marin ? 2.*c.experimentalYScale : full ? 1. : .5*n;
    const double initial=run.world.AcquireSnapshot()->Find(1)->VolumeM3();
    if (exact) {
        std::cerr<<"reservoir_m3="<<factor*initial<<" last_dx_m="<<seed.width(c.nx-1)*c.dx<<"\n";
        if (std::abs(factor*initial-1.22*.55)>1.e-12) return false;
    }
    std::vector<double> times;
    std::cout<<"time_s,h1_m,h2_m,p1_Pa,p7_Pa,volume_m3,peak_m_s,residual";
    if (marin) std::cout<<",i1_Pa_s,i7_Pa_s,peak1_Pa,peak7_Pa,cell1_Pa,cell7_Pa,wet1,wet7,raw1_Pa_s,raw7_Pa_s,gas1_Pa_s,gas7_Pa_s,film1_Pa_s,film7_Pa_s,maxPockets,maxGas_Pa";
    if (spray) std::cout<<",gap7_cells,trace7_m,base7_alpha";
    if (deposit) std::cout<<",drop7_Pa_s";
    std::cout<<'\n';
    Recorder recorder(in,track);
    recorder.shift=shift;
    recorder.phase=phase;
    if (sides) {
        recorder.first=int(std::ceil(rearX*n));
        recorder.last=int(std::floor(frontX*n));
        recorder.rows=across/5;
        const auto p=in.walls[1];
        for (int j=0;j<recorder.rows;++j) in.walls.push_back({1,MacAxis::Z,p.i,j,p.k,probeX*n-p.i-.5,0.});
    }
    if (in.walls.size()>recorder.previous.size()) return false;
    if (marin && (rate==1000 || sides)) {
        run.recorder=&recorder;
        in.observer=&recorder;
    }
    Monitor monitor{{},0,0,spray,deposit,track,factor};
    // Blok výpočtu trvá 10 ms pro oba intervaly záznamu. Omezení
    // stability a půlení při opakování pokusu jsou výhradně věcí řešiče.
    for (int tick=0;tick<=samples;++tick) {
        const double t=double(tick)/100;
        recorder.slices.clear();
        const auto start=std::chrono::steady_clock::now();
        if (tick && !run.advance(t,in)) return false;
        if (tick) times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        const auto& grid=*run.world.AcquireSnapshot()->Find(1);
        if (std::abs(grid.VolumeM3()-initial)>1.e-6*initial) return false;
        if (branches) branch(grid,in,t);
        if (marin) {
            if (sides && !recorder.balance(t,run.walls)) return false;
            if (tick && rate==1000) monitor.detail(recorder,tick);
            else {
                monitor.current=recorder.read(grid);
                monitor.pockets=run.pockets;
                monitor.maxGas=run.maxGas;
                monitor.write(t,run.walls);
            }
        } else {
            const double first=height(grid,1.5),second=height(grid,2.5);
            if (tick==115 && !(first>.01 && second>.01)) return false;
            std::cout<<t<<','<<first<<','<<second<<",0,0,"<<factor*grid.VolumeM3()
                     <<','<<grid.Projection().peakSpeed<<','<<grid.Projection().residual<<'\n';
        }
    }
    std::sort(times.begin(),times.end());
    std::cerr<<"p95_ms="<<times[(times.size()*95-1)/100]<<"\n";
    run.report(c.experimentalYScale);
    return true;
}


struct Parcel final : VolumeSeed {
    int n=0;
    bool falling=false;
    VolumeCell Cell(int i,int,int k,VolumeCell cell) const override;
    VolumeFace Face(MacAxis a,int,int,int k,VolumeFace f) const override
    {
        if (falling && a==MacAxis::X && k>=13*n/20 && f.areaM2) f.speed=.8;
        return f;
    }
};

VolumeCell Parcel::Cell(int i,int j,int k,VolumeCell cell) const
{
    const int m=n/20;
    if (falling) {
        if (i<8*m && k<13*m && k>=3*m) return {0,0,0};
        cell.alpha=(k<3*m || (k>=13*m && k<17*m && i>=8*m && i<14*m)) ? 1 : 0;
    } else cell.alpha=i>=10*m && i<16*m && j>=8*m && j<12*m && k>=m && k<4*m ? 1 : 0;
    return cell;
}

bool shape(int n,int hz,bool rotate,int cycles)
{
    if (n%20) return false;
    auto c=box(n,n,n,n/4,hz);
    c.gravity=0;
    Parcel parcel;
    parcel.n=n;
    Run run;
    if (!run.world.Prepare({{c,&parcel}})) return false;
    const auto base=run.world.AcquireSnapshot();
    VolumeInputs in;
    in.mode=VolumeMode::Advection;
    in.motion.centre={.5,.5,.125};
    if (rotate) in.motion.angularVelocity.z=3.141592653589793;
    else in.motion.velocity={1,0,.25};
    double worst=0;
    for (int i=0;i<cycles;++i) {
        for (double t:{i+.5,i+1.}) {
            if (!run.advance(t,in)) return false;
            if (rotate) in.motion.angularVelocity.z*=-1;
            const auto& g=*run.world.AcquireSnapshot()->Find(1);
            if (std::abs(g.MassKg()-base->Find(1)->MassKg())>1.e-6*base->Find(1)->MassKg()) return false;
            // Independent inverse map at both ends of each half-period.
            // At 20 cells/m the vertical shift is 2.5 layers.
            const auto& source=*base->Find(1);
            double change=0;
            for (int k=0;k<c.nz;++k) for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
                double ref=source.Cell(x,y,k)->alpha;
                if (t==i+.5) {
                    if (rotate) ref=source.Cell(y,n-1-x,k)->alpha;
                    else {
                        const int j=(x+n/2)%n,z=(k+c.nz-c.nz/2)%c.nz;
                        ref=source.Cell(j,y,z)->alpha;
                        if (c.nz%2) ref=.5*(ref+source.Cell(j,y,(z+c.nz-1)%c.nz)->alpha);
                    }
                }
                change+=std::abs(g.Cell(x,y,k)->alpha-ref);
            }
            worst=std::max(worst,change*c.dx*c.dx*c.dx/source.VolumeM3());
        }
    }
    const auto& g=*run.world.AcquireSnapshot()->Find(1);
    const auto& original=*base->Find(1);
    double l1=0,sum=0;
    Point3 diff;
    for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i) {
        const double alpha=g.Cell(i,j,k)->alpha, old=original.Cell(i,j,k)->alpha;
        if (!(alpha>=0 && alpha<=1)) return false;
        l1+=std::abs(alpha-old);
        sum+=old;
        diff=diff+Point3{i+.5,j+.5,k+.5}*(alpha-old);
    }
    const double centre=std::sqrt(diff.SquaredLength())/sum;
    const double massError=std::abs(g.MassKg()-original.MassKg());
    std::cout<<"N,Hz,L1,centroid_cells,massError_kg,maxHalfPeriodL1\n"
             <<n<<','<<hz<<','<<l1/sum<<','<<centre<<','<<massError<<','<<worst<<"\n";
    run.report();
    return centre<=1 && worst<=1.e-10 && massError<=1.e-6*original.MassKg();
}

bool falling(int n,int hz,int samples)
{
    if (n%20) return false;
    auto c=box(n,6*n/5,1,n,hz);
    Parcel parcel;
    parcel.n=n; parcel.falling=true;
    Run run;
    if (!run.world.Prepare({{c,&parcel}})) return false;
    VolumeInputs in;
    in.mode=VolumeMode::FreeSurface;
    const int floor=3*n/20;
    const double reference=std::sqrt(1./c.gravity);
    double contact=0,worst=0,flight=0;
    bool two=false;
    std::cout<<"t_s,x_m,z_m,zExact_m,gap_m,intervals,volume_m3,poolAlpha,aboveAlpha,bridges\n";
    for (int tick=0;tick<=samples;++tick) {
        const double t=double(tick)/500;
        if (tick && !run.advance(t,in)) return false;
        const auto& g=*run.world.AcquireSnapshot()->Find(1);
        double x=0,z=0,m=0;
        for (int i=0;i<c.nx;++i) for (int k=floor;k<c.nz;++k) {
            const double a=g.Cell(i,0,k)->alpha;
            m+=a;
            x+=a*(i+.5)*c.dx;
            z+=a*(k+.5)*c.dx;
        }
        if (!m) return false;
        x/=m; z/=m;
        const int col=int(x/c.dx);
        if (col<0 || col>=c.nx) return false;
        int intervals=0;
        bool wet=false;
        double gap=0;
        bool air=true;
        for (int k=0;k<c.nz;++k) {
            const double alpha=g.Cell(col,0,k)->alpha;
            if (alpha>=.5 && !wet) ++intervals;
            wet=alpha>=.5;
            if (k>=floor && wet) air=false;
            if (k>=floor && air) gap+=(1.-alpha)*c.dx;
        }
        if (intervals==2 && t>.15 && gap>c.dx) two=true;
        const double exact=.75-.5*c.gravity*t*t;
        // Detect contact anywhere across the parcel, including an off-axis
        // connection when the central column traps a separate pocket of air.
        const double lower=g.Cell(col,0,floor-1)->alpha;
        const double upper=g.Cell(col,0,floor)->alpha;
        int bridges=0;
        for (int i=0;i<c.nx;++i) {
            if (std::abs((i+.5)*c.dx-x)>.15) continue;
            bool connected=true;
            for (int k=0;k<=floor+n/20;++k)
                connected=connected && g.Cell(i,0,k)->alpha>=.5;
            if (connected) ++bridges;
        }
        if (!flight && z<=.25) flight=t;
        if (!contact) {
            worst=std::max(worst,std::abs(z-exact));
            if (bridges) contact=t;
        }
        std::cout<<t<<','<<x<<','<<z<<','<<exact<<','<<gap<<','<<intervals<<','<<g.VolumeM3()
                 <<','<<lower<<','<<upper<<','<<bridges<<"\n";
    }
    run.report();
    std::cerr<<"contact="<<contact<<" expected="<<reference<<" maxError="<<worst<<" two="<<two<<" flight="<<flight<<"\n";
    return two && std::abs(contact/reference-1)<=.05 && std::abs(flight/reference-1)<=.05 && worst<=c.dx;
}


bool particles(int n,int hz,int samples)
{
    if (n%10 || n>40) return false;
    ParticleSettings settings;
    settings.spacing=1./n;
    settings.upper={4,.5,1};
    settings.mirrorWalls=true;
    settings.physicalViscosity=true;
    ParticleLiquid pbf;
    std::vector<LiquidParticle> particles;
    for (int k=0;k<n/2;++k) for (int j=0;j<n/2;++j) for (int i=0;i<n;++i)
        particles.push_back({Point3{i+.5,j+.5,k+.5}*settings.spacing,{}});
    if (!pbf.Reset(settings,std::move(particles))) return false;
    std::vector<double> times;
    int retries=0;
    std::cout<<"time_s,h1_m,h2_m,p1_Pa,p7_Pa,volume_m3,peak_m_s,residual\n";
    for (int tick=0;tick<=samples;++tick) {
        const double t=double(tick)/100;
        const auto start=std::chrono::steady_clock::now();
        while (t-pbf.Time()>1e-12) {
            double dt=std::min(t-pbf.Time(),1./hz);
            int attempts=0;
            while (!pbf.Step(dt)) {
                if (++attempts>=12) return false;
                ++retries;
                dt*=.5;
            }
        }
        if (tick) times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        double h1=0,h2=0,peak=0;
        const double dx=settings.spacing;
        for (const auto& p:pbf.Particles()) {
            // Same two adjacent columns and half-cell weights as height().
            if (std::abs(p.position.x-1.5)<dx) h1+=dx*dx;
            if (std::abs(p.position.x-2.5)<dx) h2+=dx*dx;
            peak=std::max(peak,p.velocity.SquaredLength());
        }
        if (tick==115 && !(h1>.01 && h2>.01)) return false;
        std::cout<<t<<','<<h1<<','<<h2<<",0,0,"<<pbf.Volume()<<','<<std::sqrt(peak)<<",0\n";
    }
    std::sort(times.begin(),times.end());
    std::cerr<<"p95_ms="<<times[(times.size()*95-1)/100]<<" retries="<<retries<<"\n";
    return std::abs(pbf.Volume()-.25)<1.e-10;
}


bool jet(int n,int hz,int samples,bool spray)
{
    if (n%20) return false;
    struct Shelf final : VolumeSeed {
        int m=1;
        VolumeCell Cell(int i,int,int k,VolumeCell cell) const override
        {
            if (i<12*m && k<13*m) return {0,0,0};
            cell.alpha=k<3*m || (i<12*m && k<17*m) ? 1 : 0;
            return cell;
        }
        VolumeFace Face(MacAxis a,int,int,int k,VolumeFace f) const override
        {
            if (f.areaM2 && a==MacAxis::X && k>=13*m && k<17*m) f.speed=.8;
            return f;
        }
    } seed;
    seed.m=n/20;
    auto c=box(n,3*n/2,n/5,n,hz);
    c.experimentalSpray=spray;
    Run run;
    if (!run.world.Prepare({{c,&seed}})) return false;
    const auto initial=run.world.AcquireSnapshot();
    VolumeInputs in;
    in.mode=VolumeMode::FreeSurface;
    bool separated=false;
    std::cout<<"time_s,x_m,y_m,z_m,alpha,u_m_s,w_m_s\n";
    for (int tick=1;tick<=samples;++tick) {
        const double t=double(tick)/100;
        if (!run.advance(t,in)) return false;
        const auto state=run.world.AcquireSnapshot();
        const auto& g=*state->Find(1);
        if (std::abs(g.MassKg()-initial->Find(1)->MassKg())>1e-7) return false;
        const int col=14*seed.m;
        bool pool=false,air=false;
        for (int k=0;k<c.nz;++k) {
            VolumeProbe p;
            if (!state->Probe({(col+.5)*c.dx,.1,(k+.5)*c.dx},p)) return false;
            if (k==0 && p.cell.alpha>.9) pool=true;
            if (pool && p.cell.alpha<.01) air=true;
            if (air && p.cell.alpha>.5 && p.velocity.z<-.1) separated=true;
            if (tick%5==0) std::cout<<t<<','<<p.centre.x<<','<<p.centre.y<<','<<p.centre.z<<','
                                   <<p.cell.alpha<<','<<p.velocity.x<<','<<p.velocity.z<<"\n";
        }
    }
    run.report();
    return separated;
}

bool number(std::string_view s,int& x)
{
    const auto end=s.data()+s.size();
    auto result=std::from_chars(s.data(),end,x);
    return result.ec==std::errc{} && result.ptr==end;
}
}

int main(int argc,char** argv)
{
    int n,hz,samples;
    Features options;
    auto& [refine,spray,cut,deposit,track,plume,flight,compact,exact,capture,isolated,edge,contact,momentum,
           branches,sides,corners,rim]=options;
    for (int i=5;i<argc;++i) {
        const std::string_view arg=argv[i];
        if (arg=="--flight" && !flight) flight=true;
        else if (arg=="--compact" && !compact) compact=true;
        else if (arg=="--reservoir" && !exact) exact=true;
        else if (arg=="--capture" && !capture) capture=true;
        else if (arg=="--isolated" && !isolated) isolated=true;
        else if (arg=="--edge" && !edge) edge=true;
        else if (arg=="--contact" && !contact) contact=true;
        else if (arg=="--momentum" && !momentum) momentum=true;
        else if (arg=="--branches" && !branches) branches=true;
        else if (arg=="--sides" && !sides) sides=true;
        else if (arg=="--corners" && !corners) corners=true;
        else if (arg=="--rim" && !rim) rim=true;
        else if (arg=="--plume" && !plume) plume=true;
        else if (arg=="--track" && !track) track=true;
        else if (arg=="--crest" && !refine) refine=true;
        else if (arg=="--spray" && !spray) spray=true;
        else if (arg=="--cut" && !cut) cut=true;
        else if (arg=="--deposit" && !deposit) deposit=true;
        else return 2;
    }
    if (argc<5 || !number(argv[2],n) || !number(argv[3],hz) || !number(argv[4],samples) ||
        n<10 || n>100 || hz<10 || hz>10000 || samples<1 || samples>500) return 2;
    std::cout<<std::setprecision(14);
    std::string_view mode=argv[1];
    const auto start=std::chrono::steady_clock::now();
    // Jen pro pomocnou zkoušku citlivosti. Původní režim marin nemá
    // přepínač pro posun překážky ani sond.
    const bool shifted=mode=="offset-minus" || mode=="offset-plus" || mode=="phase";
    if (shifted && (!track || branches || sides)) return 2;
    const bool obstacle=mode=="marin" || mode=="vent" || mode=="sensor" || shifted;
    if ((plume || flight) && (!deposit || !cut)) return 2;
    if (compact && !flight) return 2;
    if ((capture || isolated) && !compact) return 2;
    if ((exact || edge) && !cut) return 2;
    if (contact && !deposit) return 2;
    if (momentum && !flight) return 2;
    if (corners && (!momentum || !cut)) return 2;
    if (rim && (!corners || !contact)) return 2;
    if (sides && 5+n/5>int(ProjectionStats::MaxProbes)) return 2;
    if ((branches || sides) && (!track || mode!="marin")) return 2;
    if (track && !cut) return 2;
    if ((cut || deposit) && (!obstacle || !spray)) return 2;
    if ((refine || spray) && !(obstacle && n>=16) && !(mode=="jet" && !refine)) return 2;
    bool ok=false;
    if (mode=="channel" || mode=="full" || mode=="marin")
        ok=channel(n,hz,samples,mode=="marin",mode=="full",100,false,options);
    else if (mode=="sensor") ok=channel(n,hz,samples,true,false,1000,false,options);
    else if (mode=="phase") ok=channel(n,hz,samples,true,false,100,false,options,0.,true);
    else if (shifted) ok=channel(n,hz,samples,true,false,100,false,options,mode=="offset-minus" ? -.01 : .01);
    else if (mode=="vent") ok=channel(n,hz,samples,true,false,100,true,options);
    else if (mode=="rotate" || mode=="translate") ok=shape(n,hz,mode=="rotate",samples);
    else if (mode=="fall") ok=falling(n,hz,samples);
    else if (mode=="pbf") ok=particles(n,hz,samples);
    else if (mode=="jet") ok=jet(n,hz,samples,spray);
    else return 2;
    std::cerr<<"elapsed_s="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"\n";
    return ok ? 0 : 1;
}
