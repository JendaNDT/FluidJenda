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

struct Run {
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
        VolumeTrial trial;
        const auto result=world.TryAdvance(end,inputs,trial);
        if (!result) {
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
            walls[q].impulsePaS+=w.impulsePaS;
            walls[q].unweightedImpulsePaS+=w.unweightedImpulsePaS;
            walls[q].gasImpulsePaS+=w.gasImpulsePaS;
            walls[q].filmImpulsePaS+=w.filmImpulsePaS;
            walls[q].dropImpulsePaS+=w.dropImpulsePaS;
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
    VolumeObstacle obstacle;
    int plane=0;
    double dx=0,dy=0;
    VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
    {
        const double x=(i+.5)*dx,y=(j+.5)*dy,z=(k+.5)*dx;
        if (cut) cell.beta=1.-obstacle.Solid(i,j,k);
        else if (marin && x>=.67 && x<.83 && y<.2 && z<.16) return {0,0,0};
        const bool reservoir=marin ? i>=plane : i<plane;
        if (reservoir) cell.alpha=std::clamp((marin ? .55 : .5)/dx-k,0.,1.);
        return cell;
    }
    VolumeFace Face(MacAxis a,int i,int j,int k,VolumeFace face) const override
    {
        if (cut) face.areaM2*=1.-obstacle.Solid(i,j,k,int(a));
        if (a==MacAxis::X && i==plane) face.areaM2=0;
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
void section(const MacGrid& grid,const VolumeInputs& in,const Run& run,double t)
{
    const auto& c=grid.Config();
    const auto& p=in.walls[1];
    const int level=p.k+1;
    const auto centre=[&](int i) { return (i+.5)*c.dx; };
    double peak=0,peakX=0,up=0,upX=0,upZ=0,down=0,downX=0;
    double bottom=0,bottomU=0,bottomW=0;
    for (int i=0;i<c.nx;++i) {
        const double x=centre(i);
        if (x<.5 || x>.95) continue;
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
        if (flux>0 && x>=.75) {
            up+=flux;
            upX+=flux*u(from);
            upZ+=flux*w;
        }
        if (flux<0 && x<=.83) {
            down-=flux;
            downX-=flux*x;
        }
    }
    std::cerr<<"rez,"<<t<<','<<peakX<<','<<peak<<','<<up<<','<<(up ? upX/up : 0.)
             <<','<<(up ? upZ/up : 0.)<<','<<bottom<<','<<bottomU<<','<<bottomW
             <<','<<down<<','<<(down ? downX/down : 0.);
    for (int idx:{2,3,1,4}) std::cerr<<','<<run.walls[idx].impulsePaS<<','<<run.walls[idx].wetFraction;
    std::cerr<<'\n';
}

bool channel(int n,int hz,int samples,bool marin,bool full,int rate,bool vent=false,bool refine=false,bool spray=false,bool cut=false,bool deposit=false,bool track=false,bool plume=false,bool flight=false)
{
    if (n%2) return false;
    // Alespoň pět buněk přes průřez překážky v rovině proudu.
    // Příčný krok i počet buněk napříč polovinou nádrže zůstávají.
    const int across=n;
    if (refine) n=std::max(n,int(std::ceil(5./.16)));
    Channel seed;
    seed.dx=1./n; seed.dy=1./across; seed.marin=marin;
    seed.cut=cut;
    seed.obstacle={{.67*n,0,0},{.83*n,.2*across,.16*n}};
    seed.plane=marin ? 2*n : n;
    // The empty headspace above z=1 prevents a rigid lid at the open rim.
    auto c=box(n,marin ? int(std::round(3.22*n)) : 4*n,marin || full ? across/2 : 1,
               marin ? n+n/4 : n,hz);
    c.experimentalSpray=spray;
    c.experimentalCuts=cut;
    c.experimentalDeposition=deposit;
    c.experimentalYScale=double(n)/across;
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
    in.gates={{1,seed.plane,c.nz}};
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
                solid+=1.-g.Cell(i,j,k)->beta;
            solid*=2*seed.dx*seed.dx*seed.dy;
            if (std::abs(solid-.16*.16*.4)>1.e-12) return false;
            std::cerr<<std::setprecision(12)<<"cut=1 solid_m3="<<solid<<" ";
        }
        if (deposit) std::cerr<<"deposit=1 ";
        std::cerr<<std::setprecision(12)<<"grid="<<c.nx<<"x"<<c.ny<<"x"<<c.nz
                 <<" cells_per_m="<<n<<","<<across<<","<<n<<" crest_m="<<(cut ? .16 : top*c.dx)
                 <<" front_m="<<(cut ? .83 : front*c.dx)<<" layers="<<top<<(spray ? " spray=1" : "")<<"\n";
        const int j=int(.026*across), z=int(.025*n), x=int(.733*n);
        in.walls={{1,MacAxis::X,front,j,z,.026*across-j-.5,.025*n-z-.5},
                  {1,MacAxis::Z,x,j,top,.733*n-x-.5,.026*across-j-.5}};
        if (track) {
            // P5 a P8 mohou zasáhnout roh. V krajní buňce chybí uzavřená
            // dolní stěna, proto uvádíme i souřadnice dostupných sond.
            const int first=int(std::ceil(.67*n)),last=int(std::floor(.83*n))-1;
            if (last<first) return false;
            std::cerr<<"section_z="<<(top+1)*c.dx<<" section_y="<<(j+.5)/across<<" probes_x=";
            for (double pos:{.806,.769,.696}) {
                const int i=std::clamp(int(pos*n),first,last);
                const double offset=i==int(pos*n) ? pos*n-i-.5 : 0.;
                in.walls.push_back({1,MacAxis::Z,i,j,top,offset,.026*across-j-.5});
                std::cerr<<(i+.5+offset)*c.dx<<',';
            }
            std::cerr<<"\n";
        }
    }
    const double factor=marin ? 2.*c.experimentalYScale : full ? 1. : .5*n;
    const double initial=run.world.AcquireSnapshot()->Find(1)->VolumeM3();
    std::vector<double> times;
    std::cout<<"time_s,h1_m,h2_m,p1_Pa,p7_Pa,volume_m3,peak_m_s,residual";
    if (marin) std::cout<<",i1_Pa_s,i7_Pa_s,peak1_Pa,peak7_Pa,cell1_Pa,cell7_Pa,wet1,wet7,raw1_Pa_s,raw7_Pa_s,gas1_Pa_s,gas7_Pa_s,film1_Pa_s,film7_Pa_s,maxPockets,maxGas_Pa";
    if (spray) std::cout<<",gap7_cells,trace7_m,base7_alpha";
    if (deposit) std::cout<<",drop7_Pa_s";
    std::cout<<'\n';
    for (int tick=0;tick<=samples;++tick) {
        const double t=double(tick)/rate;
        const auto start=std::chrono::steady_clock::now();
        if (tick && !run.advance(t,in)) return false;
        if (tick) times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
        const auto& grid=*run.world.AcquireSnapshot()->Find(1);
        const double first=height(grid,marin ? 1. : 1.5);
        const double second=height(grid,marin ? 2.66 : 2.5);
        if (!marin && tick==115 && !(first>.01 && second>.01)) return false;
        const double p1=run.walls[0].pressurePa,p7=run.walls[1].pressurePa;
        std::cout<<t<<','<<first<<','<<second<<','<<p1<<','<<p7<<','<<factor*grid.VolumeM3()
                 <<','<<grid.Projection().peakSpeed<<','<<grid.Projection().residual;
        if (marin) std::cout<<','<<run.walls[0].impulsePaS<<','<<run.walls[1].impulsePaS
                            <<','<<run.walls[0].peakPa<<','<<run.walls[1].peakPa
                            <<','<<pressure(grid,.831,-.026/c.experimentalYScale,.025,0)<<','<<pressure(grid,.733,.026/c.experimentalYScale,.165,2)
                            <<','<<run.walls[0].wetFraction<<','<<run.walls[1].wetFraction
                           <<','<<run.walls[0].unweightedImpulsePaS<<','<<run.walls[1].unweightedImpulsePaS
                           <<','<<run.walls[0].gasImpulsePaS<<','<<run.walls[1].gasImpulsePaS
                           <<','<<run.walls[0].filmImpulsePaS<<','<<run.walls[1].filmImpulsePaS
                           <<','<<run.pockets<<','<<run.maxGas;
        if (spray) {
            // Řez ve sloupci středu čidla. -1 značí chybějící hladinu.
            const auto& p=in.walls[1];
            int gap=-1;
            double trace=0;
            for (int k=p.k;k<c.nz;++k) {
                const double fill=grid.Cell(p.i,p.j,k)->alpha;
                if (fill>=.1) { gap=k-p.k; break; }
                trace+=fill*c.dx*grid.Cell(p.i,p.j,k)->beta;
            }
            std::cout<<','<<gap<<','<<trace<<','<<grid.Cell(p.i,p.j,p.k)->alpha;
        }
        if (deposit) std::cout<<','<<run.walls[1].dropImpulsePaS;
        if (track) section(grid,in,run,t);
        std::cout<<std::endl;
        if (std::abs(grid.VolumeM3()-initial)>1.e-6*initial) return false;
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
    bool refine=false,spray=false,cut=false,deposit=false,track=false,plume=false,flight=false;
    for (int i=5;i<argc;++i) {
        const std::string_view arg=argv[i];
        if (arg=="--flight" && !flight) flight=true;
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
    const bool obstacle=mode=="marin" || mode=="vent" || mode=="sensor";
    if ((plume || flight) && (!deposit || !cut)) return 2;
    if (track && !cut) return 2;
    if ((cut || deposit) && (!obstacle || !spray)) return 2;
    if ((refine || spray) && !(obstacle && n>=16) && !(mode=="jet" && !refine)) return 2;
    bool ok=false;
    if (mode=="channel" || mode=="full" || mode=="marin")
        ok=channel(n,hz,samples,mode=="marin",mode=="full",100,false,refine,spray,cut,deposit,track,plume,flight);
    else if (mode=="sensor") ok=channel(n,hz,samples*10,true,false,1000,false,refine,spray,cut,deposit,track,plume,flight);
    else if (mode=="vent") ok=channel(n,hz,samples,true,false,100,true,refine,spray,cut,deposit,track,plume,flight);
    else if (mode=="rotate" || mode=="translate") ok=shape(n,hz,mode=="rotate",samples);
    else if (mode=="fall") ok=falling(n,hz,samples);
    else if (mode=="pbf") ok=particles(n,hz,samples);
    else if (mode=="jet") ok=jet(n,hz,samples,spray);
    else return 2;
    std::cerr<<"elapsed_s="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"\n";
    return ok ? 0 : 1;
}
