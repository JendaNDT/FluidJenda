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
    WallReading walls[2]{};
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
        for (int q=0;q<2;++q) {
            const auto& w=g.Projection().walls[q];
            walls[q].impulsePaS+=w.impulsePaS;
            walls[q].unweightedImpulsePaS+=w.unweightedImpulsePaS;
            walls[q].gasImpulsePaS+=w.gasImpulsePaS;
            walls[q].filmImpulsePaS+=w.filmImpulsePaS;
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
    void report() const
    {
        std::cerr<<std::setprecision(12)<<"steps="<<steps<<" retries="<<retries<<" minDt="<<minDt
                 <<" maxDt="<<maxDt<<" limited="<<limited<<" roundoff_m3="<<roundoff
                 <<" worstStep_m3="<<maxError<<" residual="<<maxResidual<<" peak="<<peak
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
    return c;
}

struct Channel final : VolumeSeed {
    bool marin=false;
    int plane=0;
    double dx=0;
    VolumeCell Cell(int i,int j,int k,VolumeCell cell) const override
    {
        const double x=(i+.5)*dx,y=(j+.5)*dx,z=(k+.5)*dx;
        if (marin && x>=.67 && x<.83 && y<.2 && z<.16) return {0,0,0};
        const bool reservoir=marin ? i>=plane : i<plane;
        if (reservoir) cell.alpha=std::clamp((marin ? .55 : .5)/dx-k,0.,1.);
        return cell;
    }
    VolumeFace Face(MacAxis a,int i,int,int,VolumeFace face) const override
    {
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

bool channel(int n,int hz,int samples,bool marin,bool full,int rate,bool vent=false)
{
    if (n%2) return false;
    Channel seed;
    seed.dx=1./n; seed.marin=marin;
    seed.plane=marin ? 2*n : n;
    // The empty headspace above z=1 prevents a rigid lid at the open rim.
    auto c=box(n,marin ? int(std::round(3.22*n)) : 4*n,marin || full ? n/2 : 1,
               marin ? n+n/4 : n,hz);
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
        const int j=int(.026*n), z=int(.025*n), x=int(.733*n);
        in.walls={{1,MacAxis::X,front,j,z,.026*n-j-.5,.025*n-z-.5},
                  {1,MacAxis::Z,x,j,top,.733*n-x-.5,.026*n-j-.5}};
    }
    const double factor=marin ? 2. : full ? 1. : .5*n;
    const double initial=run.world.AcquireSnapshot()->Find(1)->VolumeM3();
    std::vector<double> times;
    std::cout<<"time_s,h1_m,h2_m,p1_Pa,p7_Pa,volume_m3,peak_m_s,residual";
    if (marin) std::cout<<",i1_Pa_s,i7_Pa_s,peak1_Pa,peak7_Pa,cell1_Pa,cell7_Pa,wet1,wet7,raw1_Pa_s,raw7_Pa_s,gas1_Pa_s,gas7_Pa_s,film1_Pa_s,film7_Pa_s,maxPockets,maxGas_Pa";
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
                            <<','<<pressure(grid,.831,-.026,.025,0)<<','<<pressure(grid,.733,.026,.165,2)
                            <<','<<run.walls[0].wetFraction<<','<<run.walls[1].wetFraction
                           <<','<<run.walls[0].unweightedImpulsePaS<<','<<run.walls[1].unweightedImpulsePaS
                           <<','<<run.walls[0].gasImpulsePaS<<','<<run.walls[1].gasImpulsePaS
                           <<','<<run.walls[0].filmImpulsePaS<<','<<run.walls[1].filmImpulsePaS
                           <<','<<run.pockets<<','<<run.maxGas;
        std::cout<<std::endl;
        if (std::abs(grid.VolumeM3()-initial)>1.e-6*initial) return false;
    }
    std::sort(times.begin(),times.end());
    std::cerr<<"p95_ms="<<times[(times.size()*95-1)/100]<<"\n";
    run.report();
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


bool jet(int n,int hz,int samples)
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
    if (argc!=5 || !number(argv[2],n) || !number(argv[3],hz) || !number(argv[4],samples) ||
        n<10 || n>100 || hz<10 || hz>10000 || samples<1 || samples>500) return 2;
    std::cout<<std::setprecision(14);
    std::string_view mode=argv[1];
    const auto start=std::chrono::steady_clock::now();
    bool ok=false;
    if (mode=="channel" || mode=="full" || mode=="marin")
        ok=channel(n,hz,samples,mode=="marin",mode=="full",100);
    else if (mode=="sensor") ok=channel(n,hz,samples*10,true,false,1000);
    else if (mode=="vent") ok=channel(n,hz,samples,true,false,100,true);
    else if (mode=="rotate" || mode=="translate") ok=shape(n,hz,mode=="rotate",samples);
    else if (mode=="fall") ok=falling(n,hz,samples);
    else if (mode=="pbf") ok=particles(n,hz,samples);
    else if (mode=="jet") ok=jet(n,hz,samples);
    else return 2;
    std::cerr<<"elapsed_s="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"\n";
    return ok ? 0 : 1;
}
