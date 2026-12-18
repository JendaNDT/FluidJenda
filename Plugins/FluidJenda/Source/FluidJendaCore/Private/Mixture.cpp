#include "FluidJenda/Mixture.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <utility>

namespace FluidJenda {
namespace {
constexpr double pi=3.141592653589793,gravity=9.81;
constexpr auto water=FluidMaterial::Water(),oil=FluidMaterial::Oil();
constexpr double rw=water.DensityKgM3(),ro=oil.DensityKgM3();
constexpr double delta=rw-ro;
struct Knot { double c,rho,mu,index; };
constexpr Knot table[]={{0,1000,.001,1.333},{.1,1039,.00135,1.348},{.25,1105,.00245,1.372},
    {.5,1230,.015,1.420},{.75,1370,.65,1.478},{.82,1420,10,1.495},{1,1510,50,1.535}};
bool profileOK(const PairProfile& p)
{
    if (p.temperatureC!=20 || !std::isfinite(p.tension+p.angleDeg+p.permeability+p.diffusivity+p.releaseRate))
        return false;
    if (p.kind==PairKind::Oil)
        return p.tension>=0 && p.tension<=.1 && p.angleDeg>0 && p.angleDeg<180 &&
            p.permeability>0 && p.permeability<=1.e-4 && p.diffusivity==0 && p.releaseRate==0;
    return p.kind==PairKind::Solution && p.tension==0 && p.diffusivity>=0 && p.diffusivity<=.01 &&
        p.releaseRate>=0 && p.releaseRate<=100;
}
double frac(const MixCell& c) { return c.other/(c.water+c.other); }
double density(const MixCell& c)
{
    const double x=frac(c);
    for (std::size_t i=1;i<sizeof(table)/sizeof(*table);++i) if (x<=table[i].c) {
        const auto a=table[i-1],b=table[i];
        return a.rho+(b.rho-a.rho)*((x-a.c)/(b.c-a.c));
    }
    return 0;
}
double overlap(double a,double b,double l,double h)
{
    return std::max(0.,std::min(b,h)-std::max(a,l));
}
bool nearMass(double x,double y) { return std::abs(x-y)<=1.e-10*std::max(1.,std::abs(y)); }
}
MixStatus SelectPair(FluidInteraction p,PairProfile& out)
{
    PairProfile a;
    if (p.Relation()==FluidRelation::Immiscible) {a.kind=PairKind::Oil;a.tension=.025;}
    else if (p.Relation()==FluidRelation::Soluble) {a.kind=PairKind::Solution;a.diffusivity=8.e-6;a.releaseRate=1.1;}
    else return MixStatus::UnsupportedPair;
    out=a;return MixStatus::Ok;
}
bool HoneyCharge(double added,double honey,double fraction,double& total,double& dry)
{
    if (!(added>=0 && honey>=0 && fraction>=0 && fraction<=1 && std::isfinite(added+honey))) return false;
    total=added+honey*fraction;dry=honey*(1-fraction);return true;
}
bool SolutionAt(double x,double t,MixProperties& out)
{
    if (!(x>=0 && x<=1 && t==20)) return false;
    for (std::size_t i=1;i<sizeof(table)/sizeof(*table);++i) if (x<=table[i].c) {
        const auto a=table[i-1],b=table[i];const double u=(x-a.c)/(b.c-a.c);
        out={a.rho+u*(b.rho-a.rho),std::exp(std::log(a.mu)+u*std::log(b.mu/a.mu)),
             {a.index+u*(b.index-a.index),{.28+3*x,.08+17*x,.04+54*x},{.04+x,.05+1.6*x,.07+2*x}}};
        return true;
    }
    return false;
}
Point3 OpticalSample::Transmission(double path) const
{
    if (!(path>=0 && std::isfinite(path))) return {};
    auto k=absorption+scattering;
    return {std::exp(-path*k.x),std::exp(-path*k.y),std::exp(-path*k.z)};
}

MixStatus Mixture::Start(PairProfile profile,int side,MixStart initial,double w,double b,std::uint32_t key)
{
    if (profile.kind==PairKind::None) return MixStatus::UnsupportedPair;
    if (!profileOK(profile) || side<2 || side>80 || !(w>=0 && b>=0 && w+b>0 && w+b<=2) || !key)
        return MixStatus::Invalid;
    const bool immiscible=profile.kind==PairKind::Oil;
    if (immiscible && (side%10 || std::abs(w/rw+b/ro-.0007)>1.e-14 ||
        (initial!=MixStart::Layered && initial!=MixStart::Inverted &&
         initial!=MixStart::Stirred && initial!=MixStart::Drop))) return MixStatus::Invalid;
    if (!immiscible && ((initial!=MixStart::Uniform && initial!=MixStart::Dissolving &&
        initial!=MixStart::Cosine) || (initial!=MixStart::Uniform && (w<=0 || b<=0)))) return MixStatus::Invalid;
    Mixture a;
    a.cfg=profile;a.map=key;a.n=side;a.nz=immiscible?side*7/10:side;
    a.initialWater=w;a.initialOther=b;
    const int plane=side*side,count=plane*a.nz;
    const double dx=a.Pitch(),vol=dx*dx*dx;
    a.cells.resize(count);
    if (immiscible) {
        std::vector<int> order(count);
        std::iota(order.begin(),order.end(),0);
        if (initial==MixStart::Layered) std::reverse(order.begin(),order.end());
        if (initial==MixStart::Drop || initial==MixStart::Stirred) {
            std::vector<double> keyField(count);
            for (int i=0;i<count;++i) {
                const double x=(i%side+.5)/side,y=((i/side)%side+.5)/side,z=(i/plane+.5)/side;
                keyField[i]=initial==MixStart::Drop?(x-.5)*(x-.5)+(y-.5)*(y-.5)+(z-.35)*(z-.35):
                    std::sin(12*x+7*z)*std::cos(16*y-9*z)+.45*std::cos(25*z+8*y)+.35*z;
            }
            std::stable_sort(order.begin(),order.end(),[&](int i,int j){return keyField[i]<keyField[j];});
        }
        double units=b/(ro*vol);
        if (std::abs(units-std::round(units))<1.e-8) units=std::round(units);
        for (int j=0;j<count;++j) {
            const double f=std::clamp(units-j,0.,1.);
            a.cells[order[j]]={rw*vol*(1-f),ro*vol*f,0};
        }
    } else {
        const int bottom=std::max(1,side/4);
        for (int i=0;i<count;++i) {
            auto& cell=a.cells[i];
            if (initial==MixStart::Dissolving) cell={w/count,0,i/plane<bottom?b/(bottom*plane):0};
            else {
                const double c=b/(w+b);
                const double x=initial==MixStart::Uniform?c:c+.8*std::min(c,1-c)*std::cos(pi*(i%side+.5)/side);
                cell={(w+b)*(1-x)/count,(w+b)*x/count,0};
            }
        }
    }
    if (!a.Valid()) return MixStatus::Invalid;
    *this=std::move(a);
    return ThinLayer()?MixStatus::ThinLayer:MixStatus::Ok;
}
bool Mixture::ThinLayer() const
{
    const double thin=std::min(initialWater/rw,initialOther/ro);
    return cfg.kind==PairKind::Oil && thin>0 && thin<.01*Pitch()*8-1.e-15;
}
bool Mixture::Valid() const
{
    if (!map || !profileOK(cfg) || n<2 || n>80 || nz!=(cfg.kind==PairKind::Oil?n*7/10:n) ||
        (cfg.kind==PairKind::Oil && n%10) || cells.size()!=std::size_t(n*n*nz) ||
        !(time>=0 && speed>=0 && residual>=0 && initialWater>=0 && initialOther>=0 &&
          initialWater+initialOther>0 && initialWater+initialOther<=2 && std::isfinite(time+speed+residual))) return false;
    const double dx=Pitch(),vol=dx*dx*dx;
    double a=0,b=0;
    for (const auto& c:cells) {
        if (!(c.water>=0 && c.other>=0 && c.reserve>=0 && c.water+c.other>0)) return false;
        if (cfg.kind==PairKind::Oil && (c.reserve!=0 || std::abs(c.water/rw+c.other/ro-vol)>vol*1.e-9))
            return false;
        a+=c.water;b+=c.other+c.reserve;
    }
    return nearMass(a,initialWater) && nearMass(b,initialOther);
}
bool Mixture::Step(double dt,MixDrive drive)
{
    if (cells.empty() || !(dt>0 && dt<=.1 && time+dt>time) || tick==UINT64_MAX ||
        !(drive.tankAcceleration.SquaredLength()<=400 && std::abs(drive.stir)<=1)) return false;
    const bool two=cfg.kind==PairKind::Oil;
    if ((two && drive.stir!=0) || (!two && drive.tankAcceleration.SquaredLength()!=0)) return false;
    Mixture a=*this;
    if (!(two?a.OilStep(dt,drive.tankAcceleration):a.SolutionStep(dt,drive.stir))) return false;
    ++a.tick;a.time+=dt;
    if (!a.Valid()) return false;
    *this=std::move(a);
    return true;
}

bool Mixture::OilStep(double dt,Point3 acceleration)
{
    const double d=Pitch(),vol=d*d*d;
    const int plane=n*n,size=int(cells.size());
    const double muO=oil.DynamicViscosityPaS(),muW=water.DynamicViscosityPaS();
    const double mo=cfg.permeability/muO,mw=cfg.permeability/muW;
    const double contact=cfg.angleDeg==90?0:std::cos(cfg.angleDeg*pi/180.);
    const double g[3]={-acceleration.x,-acceleration.y,-gravity-acceleration.z};
    const int stride[3]={1,n,plane};
    std::vector<double> f(size),potential(size),height(plane);
    for (int i=0;i<size;++i) {
        f[i]=std::clamp(cells[i].other/(ro*vol),0.,1.);
        height[i%plane]+=f[i]*d;
    }
    // Discrete gradient-energy potential. Ghost fractions specify wall affinity.
    for (int i=0;i<size;++i) {
        const int x=i%n,y=(i/n)%n,z=i/plane;
        const double wall=std::clamp(f[i]+.5*contact,0.,1.);
        const double sum=(x?f[i-1]:wall)+(x+1<n?f[i+1]:wall)+(y?f[i-n]:wall)+
            (y+1<n?f[i+n]:wall)+(z?f[i-plane]:wall)+(z+1<nz?f[i+plane]:wall);
        potential[i]=delta*gravity*height[i%plane]+cfg.tension*(6*f[i]-sum)/(36*d);
    }
    speed=0;residual=0;
    std::vector<double> change(size);
    for (int axis=0;axis<3;++axis) {
        const int s=stride[axis],length=axis==2?nz:n;
        std::fill(change.begin(),change.end(),0.);
        for (int i=0;i<size-s;++i) {
            const int j=i+s;
            if ((i/s)%length==length-1 || (f[i]==f[j] && (f[i]==0 || f[i]==1))) continue;
            // Shared face pressure eliminates the sum of the two volume fluxes.
            // Opposite interface forces are a pressure difference per metre.
            const double cap=.5*(potential[i]-potential[j])/d;
            const double fo=ro*g[axis]+cap,fw=rw*g[axis]-cap;
            const double gradP=(mo*fo+mw*fw)/(mo+mw);
            const double u=mo*(fo-gradP),v=mw*(fw-gradP);
            residual=std::max(residual,std::abs(u+v));
            // Bound the relative displacement. The same signed exchange is
            // debited and credited, even when either phase limits the move.
            const double velocity=std::clamp(.5*(u-v),-.45*d/dt,.45*d/dt);
            const double q=velocity*(velocity>0?f[i]*(1-f[j]):f[j]*(1-f[i]));
            change[i]-=q*dt/d;change[j]+=q*dt/d;
            speed=std::max(speed,std::abs(q));
        }
        for (int i=0;i<size;++i) {
            f[i]+=change[i];
            if (!(f[i]>=-1.e-14 && f[i]<=1+1.e-14)) return false;
            f[i]=std::clamp(f[i],0.,1.);
        }
    }
    for (int i=0;i<size;++i) cells[i]={rw*vol*(1-f[i]),ro*vol*f[i],0};
    return true;
}

bool Mixture::SolutionStep(double dt,double stir)
{
    const double d=Pitch(),lambda=dt*cfg.diffusivity/(d*d);
    if (lambda>1./12 || std::abs(stir)*dt/d>.24) return false;
    const double part=-std::expm1(-cfg.releaseRate*dt);
    for (auto& c:cells) {
        const double m=c.reserve*part;c.reserve-=m;c.other+=m;
    }
    // No-through-flow stream function at cell corners. A second transverse
    // roll exchanges Y/Z layers. Donor flux carries both masses together.
    std::vector<double> sine(n+1);
    for (int i=1;i<n;++i) sine[i]=std::sin(pi*i/n);
    auto next=cells;
    speed=0;residual=0;
    const int plane=n*n;
    for (int i=0;i<int(cells.size());++i) {
        const int x=i%n,y=i/n%n,z=i/plane;
        const double k=stir*n/pi;
        const auto flux=[&](int j,double u) {
            const auto& src=cells[u>=0?i:j];
            const double ratio=u*dt/d;
            const double w=src.water*ratio,b=src.other*ratio;
            next[i].water-=w;next[j].water+=w;
            next[i].other-=b;next[j].other+=b;
            speed=std::max(speed,std::abs(u));
        };
        if (x+1<n) flux(i+1,k*sine[x+1]*(sine[z+1]-sine[z]));
        if (y+1<n) flux(i+n,.65*k*sine[y+1]*(sine[z+1]-sine[z]));
        if (z+1<n) flux(i+plane,-k*sine[z+1]*(sine[x+1]-sine[x]+.65*(sine[y+1]-sine[y])));
    }
    cells.swap(next);next=cells;
    for (int i=0;i<int(cells.size());++i) {
        const auto& a=cells[i];
        const auto exchange=[&](int j){
            const auto& b=cells[j];
            const double m=a.water+a.other,l=b.water+b.other;
            const double q=lambda*(2*m*l/(m+l))*(frac(a)-frac(b));
            next[i].other-=q;next[j].other+=q;
            next[i].water+=q;next[j].water-=q;
        };
        if (i%n+1<n) exchange(i+1);
        if (i/n%n+1<n) exchange(i+n);
        if (i/plane+1<n) exchange(i+plane);
    }
    cells.swap(next);
    return true;
}
MixTotals Mixture::Totals() const
{
    MixTotals a;
    if (cells.empty()) return a;
    for (const auto& c:cells) {
        a.kg.water+=c.water;a.kg.other+=c.other;a.kg.reserve+=c.reserve;
        if (cfg.kind==PairKind::Oil) {
            a.overlap+=std::min(c.water/rw,c.other/ro);
            a.volume+=c.water/rw+c.other/ro;
        } else a.volume+=(c.water+c.other)/density(c);
    }
    const double m=a.kg.water+a.kg.other;
    a.mean=a.kg.other/m;
    const double level=initialWater/rw/.01;
    for (int i=0;i<int(cells.size());++i) {
        const auto& c=cells[i];
        const double diff=frac(c)-a.mean;
        a.variance+=(c.water+c.other)*diff*diff/m;
        if (cfg.kind==PairKind::Oil)
            a.oilBelow+=c.other/ro*std::clamp(level/Pitch()-i/(n*n),0.,1.);
    }
    return a;
}
MixSample Mixture::Sample(Point3 p) const
{
    MixSample out;
    const double d=Pitch();
    if (cells.empty() || !(p.x>=0 && p.y>=0 && p.x/d<n && p.y/d<n && p.z>=0 && std::isfinite(p.z))) return out;
    const int base=int(p.y/d)*n+int(p.x/d);
    double z=0;
    for (int k=0;k<nz;++k) {
        const MixCell& c=cells[base+k*n*n];
        const double m=c.water+c.other;
        const double depth=cfg.kind==PairKind::Oil?d:m/(density(c)*d*d);
        const double top=cfg.kind==PairKind::Oil?(k+1)*d:z+depth;
        if (p.z<top) {
            out.pressurePa+=gravity*m/(d*d)*std::min(1.,(top-p.z)/depth);
            if (out.medium==Medium::Outside) {
                out.masses=c;out.otherMassFraction=frac(c);
                if (cfg.kind==PairKind::Solution) {
                    out.medium=Medium::Solution;out.layer=3;
                    SolutionAt(frac(c),cfg.temperatureC,out.fluid);
                } else {
                    const double f=std::clamp(c.other/(ro*d*d*d),0.,1.);
                    out.oilVolumeFraction=f;
                    out.medium=f<1.e-6?Medium::Water:f>1-1.e-6?Medium::Oil:Medium::Interface;
                    out.layer=out.medium==Medium::Water?1:out.medium==Medium::Oil?2:0;
                    out.fluid={rw*(1-f)+ro*f,water.DynamicViscosityPaS()*(1-f)+oil.DynamicViscosityPaS()*f,
                        {1.333+.134*f,{.28+.5*f,.08+3*f,.04+22*f},{.04+.4*f,.05+.5*f,.07+.75*f}}};
                }
            }
        }
        z=top;
    }
    return out;
}
Displacement Mixture::Buoyancy(Point3 lo,Point3 hi) const
{
    Displacement a;
    if (cfg.kind!=PairKind::Oil || !(lo.x<hi.x && lo.y<hi.y && lo.z<hi.z &&
        std::isfinite(lo.SquaredLength()+hi.SquaredLength()))) return a;
    const double d=Pitch();
    for (int z=0;z<nz;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
        const double v=overlap(lo.x,hi.x,d*x,d*(x+1))*overlap(lo.y,hi.y,d*y,d*(y+1))*
                       overlap(lo.z,hi.z,d*z,d*(z+1));
        const auto& c=cells[(z*n+y)*n+x];
        const double f=std::clamp(c.other/(ro*d*d*d),0.,1.);
        a.oilM3+=v*f;a.waterM3+=v*(1-f);
    }
    a.forceN=gravity*(a.waterM3*rw+a.oilM3*ro);
    return a;
}
InterfaceStats Mixture::Droplets() const
{
    InterfaceStats result;
    if (cfg.kind!=PairKind::Oil) return result;
    const int plane=n*n,size=int(cells.size());
    const double d=Pitch(),half=.5*ro*d*d*d;
    std::vector<bool> used(size);
    std::vector<int> todo;
    for (int i=0;i<size;++i) {
        if (used[i] || cells[i].other<=half) continue;
        used[i]=true;todo.push_back(i);
        bool touchingTop=false;double volume=0;
        while (!todo.empty()) {
            const int j=todo.back();todo.pop_back();
            volume+=cells[j].other/ro;
            touchingTop|=j>=size-plane;
            const auto visit=[&](int k){
                if (!used[k] && cells[k].other>half) {todo.push_back(k);used[k]=true;}
            };
            if (j%n) visit(j-1);
            if (j%n+1<n) visit(j+1);
            if (j/n%n) visit(j-n);
            if (j/n%n+1<n) visit(j+n);
            if (j>=plane) visit(j-plane);
            if (j+plane<size) visit(j+plane);
        }
        if (!touchingTop) {
            ++result.drops;
            result.largestDropDiameter=std::max(result.largestDropDiameter,std::cbrt(6*volume/pi));
        }
    }
    return result;
}
}
