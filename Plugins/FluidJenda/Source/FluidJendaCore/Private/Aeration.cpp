#include "FluidJenda/Aeration.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numeric>
#include <utility>

namespace FluidJenda {
namespace {
bool wet(const Flow& g,std::size_t i)
{
    return !g.cells[i].solid && g.cells[i].water.h>g.dry;
}
bool gridOK(const Flow& g)
{
    return g.nx>0 && g.ny>0 && g.cells.size()==std::size_t(g.nx)*g.ny &&
        g.cells.size()<=1048576 && g.time>=0 && g.dx>0 && g.dry>=0 &&
        std::isfinite(g.dx*g.dx+g.time+g.dry) && g.dx*g.dx>0;
}
bool settingsOK(const FoamSettings& c)
{
    return c.halfLife>0 && c.start>c.stop && c.stop>0 && c.areaPerJ>=0 &&
        c.rise>0 && c.maxDepth>0 && std::isfinite(c.halfLife+c.start+c.areaPerJ+c.rise+c.maxDepth);
}
std::size_t column(const Flow& g,Point3 p)
{
    const double x=p.x/g.dx,y=p.y/g.dx;
    if (!(x>=0 && x<g.nx && y>=0 && y<g.ny && std::isfinite(p.SquaredLength()))) return g.cells.size();
    return std::size_t(y)*g.nx+std::size_t(x);
}
// The donor must overtop the shared face. No wrap between rows.
bool connected(const Flow& g,std::size_t i,int x,int y)
{
    const int a=int(i%g.nx)+x,b=int(i/g.nx)+y;
    if (a<0 || b<0 || a>=g.nx || b>=g.ny) return false;
    const auto j=std::size_t(b)*g.nx+a;
    const auto& face=g.cells[std::min(i,j)];
    const auto& c=g.cells[i];
    return wet(g,j) && c.bed+c.water.h>std::max(g.cells[j].bed,x?face.east:face.north);
}
bool validAir(const Flow& g,const AirSample& b)
{
    const auto i=column(g,b.position);
    return i<g.cells.size() && wet(g,i) && b.position.z>0 && b.position.z<=g.cells[i].water.h &&
        b.radius>0 && b.rise>0 && b.air>0 && std::isfinite(b.radius+b.rise+b.air);
}
}

bool Aeration::Reset(const Flow& g,FoamSettings settings)
{
    if (!gridOK(g) || !settingsOK(settings)) return false;
    cfg=settings;nx=g.nx;ny=g.ny;dx=g.dx;material=g.Material().Id();time=g.time;
    patches.assign(g.cells.size(),{});bubbles.clear();balance={};
    return true;
}
bool Aeration::Compatible(const Flow& g) const
{
    if (!gridOK(g) || !settingsOK(cfg) || nx!=g.nx || ny!=g.ny || dx!=g.dx ||
        material!=g.Material().Id() || patches.size()!=g.cells.size() || time!=g.time ||
        bubbles.size()>65536) return false;
    const auto& a=balance;
    if (!(a.generated>=0 && a.returned>=0 && a.decayed>=0 && a.dried>=0 && a.saturated>=0 &&
          a.vented>=0 && a.discarded>=0 && std::isfinite(a.generated+a.returned+a.decayed+
            a.dried+a.saturated+a.vented+a.discarded))) return false;
    for (std::size_t i=0;i<patches.size();++i) {
        const auto& p=patches[i];
        if (!(p.area>=0 && p.area<=dx*dx && p.since>=0 && p.duration>=0 &&
              p.since+p.duration<=time+1.e-9) || ((p.active || p.area>0) && !wet(g,i)) ||
              (p.active && (!p.source || column(g,p.position)!=i))) return false;
    }
    for (const auto& b:bubbles) if (!validAir(g,b)) return false;
    return true;
}
double Aeration::Area() const
{
    double a=0;
    for (const auto& p:patches) a+=p.area;
    return a;
}
void Aeration::Deposit(std::size_t i,double area)
{
    auto& p=patches[i];
    const double sum=p.area+area;
    p.area=std::min(sum,dx*dx);
    balance.saturated+=sum-p.area;
}
bool Aeration::Seed(const Flow& g,std::size_t i,double area)
{
    if (i>=patches.size() || !Compatible(g) || !wet(g,i) || !(area>=0 && std::isfinite(balance.generated+area))) return false;
    balance.generated+=area;
    Deposit(i,area);
    return true;
}
bool Aeration::AddAir(const Flow& g,AirSample sample)
{
    if (bubbles.size()>=65536 || !Compatible(g) || !validAir(g,sample)) return false;
    bubbles.push_back(sample);
    return true;
}
bool Aeration::Advance(const Flow& g,double dt,const std::vector<FoamInput>& sources)
{
    if (!gridOK(g) || !(dt>0 && g.time>time && std::abs(time+dt-g.time)<=1.e-9) ||
        nx!=g.nx || ny!=g.ny || dx!=g.dx || material!=g.Material().Id()) return false;
    auto trial=*this;
    if (!trial.Update(g,dt,sources) || !trial.Compatible(g)) return false;
    *this=std::move(trial);
    return true;
}
bool Aeration::Update(const Flow& g,double dt,const std::vector<FoamInput>& sources)
{
    const double keep=std::exp2(-dt/cfg.halfLife);
    std::vector<double> area(patches.size());
    for (std::size_t i=0;i<patches.size();++i) {
        auto& p=patches[i];
        const auto& c=g.cells[i];const auto& w=c.water;
        if (!c.Valid() || !std::isfinite(w.h+c.bed+c.east+c.north+w.qx+w.qy)) return false;
        if (!wet(g,i)) {balance.dried+=p.area;p={};continue;}
        const double x=dt*w.qx/(dx*w.h),y=dt*w.qy/(dx*w.h);
        if (!(std::abs(x)+std::abs(y)<=1.000000000001)) return false;
        const double left=p.area*keep;
        balance.decayed+=p.area-left;
        double rest=left;
        const auto send=[&](double amount,int a,int b){
            if (amount>0 && connected(g,i,a,b)) {
                const double transfer=std::min(rest,amount*left);
                rest-=transfer;area[std::size_t(int(i)+a+b*nx)]+=transfer;
            }
        };
        send(std::abs(x),x>0?1:-1,0);send(std::abs(y),0,y>0?1:-1);
        area[i]+=rest;p.area=0;
    }
    for (std::size_t i=0;i<area.size();++i) Deposit(i,area[i]);

    std::size_t n=0;
    for (auto b:bubbles) {
        auto& p=b.position;
        auto i=column(g,p);
        if (i>=patches.size()) return false;
        if (!wet(g,i)) {balance.discarded+=b.air;continue;}
        const auto w=g.cells[i].water;
        // Split the path at grid faces so a diagonal cannot jump a wall.
        const auto move=[&](double u,bool horizontal){
            Point3 next=p;
            (horizontal?next.x:next.y)+=u*dt;
            const auto j=column(g,next);
            const int direction=u>0?1:-1;
            if (j==i || (j<patches.size() && connected(g,i,horizontal?direction:0,horizontal?0:direction))) {
                p=next;i=j;
            }
        };
        move(w.qx/w.h,true);move(w.qy/w.h,false);
        p.z=std::min(p.z,g.cells[i].water.h)-dt*b.rise;
        if (p.z<=1.e-12) {
            balance.vented+=b.air;
            const double foam=.12*b.air/b.radius;
            balance.returned+=foam;Deposit(i,foam);
        } else bubbles[n++]=b;
    }
    bubbles.resize(n);
    std::vector<bool> now(patches.size());
    for (const auto& s:sources) {
        const auto i=column(g,s.position);
        if (!s.source || i>=patches.size() || !wet(g,i) ||
            !(s.energy>=0 && s.relativeSpeed>=0 && s.shear>=0 && s.overflow>=0)) return false;
        // Dimensionless empirical cue. Translating water alone is not a source.
        const double work=s.energy*(1+std::min(5.,s.relativeSpeed)*.2)
            +dt*(.0001*s.shear+.05*g.Material().DensityKgM3()*s.overflow*s.relativeSpeed*s.relativeSpeed);
        const double activity=work/(dt+.0001);
        if (!std::isfinite(activity+s.relativeSpeed)) return false;
        auto& p=patches[i];
        if (activity<((p.active && p.source==s.source)?cfg.stop:cfg.start)) continue;
        if (!p.active || p.source!=s.source) p.since=time;
        p.active=true;p.source=s.source;p.position=s.position;p.duration=g.time-p.since;now[i]=true;
        const double born=cfg.areaPerJ*work;
        balance.generated+=born;Deposit(i,born);
        if (s.energy>0) {
            const double r=.0006+.00025*std::min(4.,s.relativeSpeed);
            const double depth=std::min({cfg.maxDepth,.8*g.cells[i].water.h,.02+.05*s.relativeSpeed});
            const double air=work*.00018;
            if (bubbles.size()<65536)
                bubbles.push_back({{s.position.x,s.position.y,depth},r,cfg.rise*std::sqrt(r/.001),air});
            else balance.discarded+=air;
        }
    }
    for (std::size_t i=0;i<patches.size();++i) patches[i].active=now[i];
    time=g.time;
    return true;
}
bool Aeration::Remap(const Flow& g)
{
    if (!gridOK(g) || g.time!=time || g.Material().Id()!=material ||
        !((nx*2==g.nx && ny*2==g.ny && dx==2*g.dx) ||
          (g.nx*2==nx && g.ny*2==ny && g.dx==2*dx))) return false;
    auto trial=*this;
    trial.nx=g.nx;trial.ny=g.ny;trial.dx=g.dx;trial.patches.assign(g.cells.size(),{});
    const int k=g.nx>nx?2:1;
    for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) {
        const auto& p=patches[j*nx+i];
        for (int y=0;y<k;++y) for (int x=0;x<k;++x)
            trial.Deposit(std::size_t((j*k+y)*k/2)*g.nx+(i*k+x)*k/2,p.area/(k*k));
        if (p.active) {
            const auto index=column(g,p.position);
            if (index>=g.cells.size()) return false;
            auto& dst=trial.patches[index];
            const double a=dst.area;dst=p;dst.area=a;
        }
    }
    if (!trial.Compatible(g)) return false;
    *this=std::move(trial);return true;
}
std::vector<FoamLook> Aeration::Appearance(const Flow& g) const
{
    if (!Compatible(g)) return {};
    std::vector<FoamLook> out(patches.size());
    for (const auto& b:bubbles) {
        const auto i=column(g,b.position);
        out[i].airFraction+=b.air/(dx*dx*g.cells[i].water.h);
    }
    for (std::size_t i=0;i<out.size();++i) {
        auto& a=out[i];
        a.coverage=patches[i].area/(dx*dx);
        a.airFraction=std::min(1.,a.airFraction);
        a.haze=-std::expm1(-24*a.airFraction);
        a.brightening=1-(1-a.coverage)*(1-.7*a.haze);
    }
    return out;
}

StreamConnectivity MeasureStream(const ParticleLiquid& l,double supports)
{
    const auto& water=l.Particles();
    const double d=l.Spacing()*supports;
    if (!(d>0 && std::isfinite(d))) return {};
    std::vector<std::size_t> root(water.size()),size(water.size(),1);
    std::iota(root.begin(),root.end(),0);
    const auto find=[&](std::size_t a){
        while (root[a]!=a) {root[a]=root[root[a]];a=root[a];}
        return a;
    };
    using Key=std::array<int,3>;
    std::map<Key,std::vector<std::size_t>> bins;
    for (std::size_t i=0;i<water.size();++i) {
        const auto p=water[i].position-l.Lower();
        if (!(std::max({p.x,p.y,p.z})/d<1.e9)) return {};
        const int x=int(p.x/d),y=int(p.y/d),z=int(p.z/d);
        for (int a=-1;a<=1;++a) for (int b=-1;b<=1;++b) for (int c=-1;c<=1;++c) {
            const auto it=bins.find({x+a,y+b,z+c});
            if (it==bins.end()) continue;
            for (auto j:it->second) if ((water[i].position-water[j].position).SquaredLength()<=d*d) {
                auto u=find(i),v=find(j);
                if (u!=v) {root[v]=u;size[u]+=size[v];}
            }
        }
        bins[{x,y,z}].push_back(i);
    }
    StreamConnectivity result;
    for (std::size_t i=0;i<root.size();++i) if (root[i]==i) {
        ++result.components;result.largest=std::max(result.largest,size[i]);
        if (size[i]==1) ++result.isolated;
    }
    return result;
}
}
