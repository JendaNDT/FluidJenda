#include "FluidJenda/SurfaceExchange.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace FluidJenda {
namespace {
PoolStatus classifyPool(const Flow& g,const SurfaceWaves& w)
{
    if (g.cells.empty() || g.nx<1 || g.ny<1 || g.cells.size()!=std::size_t(g.nx)*g.ny ||
        !(g.time>=0 && g.dry>=0 && g.dx>0 && std::isfinite(g.time+g.dry+g.dx)))
        return PoolStatus::Invalid;
    if (!w.Ready()) return PoolStatus::Disabled;
    const auto& p=w.Pool();
    if (std::abs(w.Time()-g.time)>1.e-9 || p.fluid!=g.Material()) return PoolStatus::Invalid;
    if (std::abs(p.length-g.nx*g.dx)>1.e-10 || std::abs(p.width-g.ny*g.dx)>1.e-10)
        return PoolStatus::Geometry;
    if (g.openEast || !g.sources.empty() || !g.westFlux.empty() || !g.westGhost.empty())
        return PoolStatus::Boundary;
    const auto& first=g.cells.front();
    for (const auto& c:g.cells) {
        const auto& s=c.water;
        if (!c.Valid() || !std::isfinite(s.h+s.qx+s.qy+c.bed+c.east+c.north)) return PoolStatus::Invalid;
        if (c.solid || c.east>c.bed || c.north>c.bed) return PoolStatus::Boundary;
        if (s.h<=g.dry) return PoolStatus::Dry;
        if (c.bed!=first.bed) return PoolStatus::Bed;
        if (s.h!=first.water.h || std::abs(s.h-p.depth)>.01*p.depth) return PoolStatus::Depth;
    }
    return w.AmplitudeBound()>.05*p.depth ? PoolStatus::Amplitude : PoolStatus::Coupled;
}
Point3 crossImpact(Point3 a,Point3 b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
}

PoolStatus SurfaceExchange::Classify(const Flow& grid,const SurfaceWaves& waves)
{
    return classifyPool(grid,waves);
}

bool SurfaceExchange::ReadPool(const Flow& g,const SurfaceWaves& waves,Point3 p,PoolReading& out) const
{
    PoolReading r;
    std::size_t i;
    if (!Column(g,p,i,r.base)) return false;
    r.status=classifyPool(g,waves);
    if (r.status==PoolStatus::Invalid) return false;
    if (r.status==PoolStatus::Coupled && !waves.Sample(p.x-origin.x,p.y-origin.y,r.wave)) return false;
    out=r;
    return true;
}

bool SurfaceExchange::LandWaves(Flow& g,ParticleLiquid& l,const std::vector<std::size_t>& indices,
                                SurfaceWaves& waves,ImpactReport& out,double efficiency) const
{
    if (indices.empty() || indices.size()>l.state.size() || !(efficiency>=0 && efficiency<=1) ||
        g.Material()!=l.Material() || std::abs(g.time-l.Time())>1.e-9) return false;
    ImpactReport r;
    r.time=g.time;
    r.status=classifyPool(g,waves);
    if (r.status==PoolStatus::Invalid) return false;
    const auto& pool=waves.Pool();
    const double area=g.dx*g.dx,rho=g.Material().DensityKgM3(),d=l.Spacing(),mass=rho*d*d*d;
    r.rise=d*d*d*indices.size()/(area*g.cells.size());
    if (r.status==PoolStatus::Coupled &&
        std::abs(g.cells.front().water.h+r.rise-pool.depth)>.01*pool.depth) r.status=PoolStatus::Depth;
    if (r.status!=PoolStatus::Coupled) {
        if (!Land(g,l,indices,r.receipt)) return false;
        waves=SurfaceWaves{};
        r.rise=0;
        out=std::move(r);
        return true;
    }

    auto order=indices;
    std::sort(order.begin(),order.end());
    if (order.back()>=l.state.size() || std::adjacent_find(order.begin(),order.end())!=order.end()) return false;
    const double radius=std::max({2*d,pool.length/pool.modesX,pool.width/pool.modesY});
    const double h=g.cells.front().water.h,level=origin.z+g.cells.front().bed+h;
    const double dh=(h+r.rise)-h;
    if (!(dh>0 && std::abs(dh-r.rise)<=1.e-8*r.rise)) return false;
    std::vector<State> next;
    next.reserve(g.cells.size());
    for (const auto& c:g.cells) next.push_back({c.water.h+r.rise,c.water.qx,c.water.qy});
    double normalJ=0;
    for (const auto index:order) {
        const auto a=l.state[index];
        const Point3 p=a.position,v=a.velocity;
        std::size_t i;
        double base;
        WaveSample s;
        if (!Column(g,p,i,base) || !waves.Sample(p.x-origin.x,p.y-origin.y,s) ||
            p.z>base+s.elevation+l.ContactRadius() || p.z<base+s.elevation-l.ContactRadius()) return false;
        const double inv=1/std::sqrt(1+s.slopeX*s.slopeX+s.slopeY*s.slopeY);
        const Point3 n{-s.slopeX*inv,-s.slopeY*inv,inv};
        const double approach=std::max(0.,(s.verticalSpeed-v.z)*inv-v.x*n.x-v.y*n.y);
        const double speed=std::min(approach,std::max(0.,-v.z));
        r.events.push_back({index,i,p,n,mass,approach,radius,mass*speed});
        normalJ+=.5*mass*speed*speed;
        r.incomingJ+=mass*(.5*v.SquaredLength()+9.81*(p.z-level)); // datum at old level
        r.receipt.massKg+=mass;
        r.receipt.volume+=d*d*d;
        r.receipt.momentum=r.receipt.momentum+v*mass;
        const Point3 cellCentre=origin+Point3{(i%g.nx+.5)*g.dx,(i/g.nx+.5)*g.dx,
                                               g.cells[i].bed+.5*next[i].h};
        r.supportMoment=r.supportMoment+crossImpact(p,v*mass)-crossImpact(cellCentre,{mass*v.x,mass*v.y,0});
        next[i].qx+=mass*v.x/(rho*area);
        next[i].qy+=mass*v.y/(rho*area);
    }
    // Potential energy relative to the old free surface. The transfer is
    // instantaneous, so gravity during flight has already entered v.
    r.gridDeltaJ=.5*rho*area*g.cells.size()*9.81*dh*dh;
    const auto kinetic=[](State s){return (s.qx*s.qx+s.qy*s.qy)/s.h;};
    double px=0,py=0;
    for (std::size_t i=0;i<next.size();++i) {
        const auto old=g.cells[i].water;
        r.gridDeltaJ+=.5*rho*area*(kinetic(next[i])-kinetic(old));
        px+=(next[i].qx-old.qx)*rho*area;
        py+=(next[i].qy-old.qy)*rho*area;
        // A pre-existing column's centre of momentum rises with its depth.
        r.supportMoment=r.supportMoment-crossImpact({0,0,.5*dh},{old.qx*rho*area,old.qy*rho*area,0});
    }
    if (!std::isfinite(r.incomingJ+r.gridDeltaJ+normalJ+r.supportMoment.SquaredLength()) ||
        std::abs(px-r.receipt.momentum.x)>1.e-9 || std::abs(py-r.receipt.momentum.y)>1.e-9 ||
        r.gridDeltaJ>r.incomingJ+1.e-12) return false;
    r.budgetJ=efficiency*std::min(normalJ,std::max(0.,r.incomingJ-r.gridDeltaJ));
    const double initial=waves.EnergyJ();
    SurfaceWaves candidate;
    const auto trial=[&](double factor) {
        candidate=waves;
        for (const auto& e:r.events)
            if (!candidate.Impact(e.position.x-origin.x,e.position.y-origin.y,e.radius,e.pressureNs*factor))
                return false;
        r.waveDeltaJ=candidate.EnergyJ()-initial;
        return std::isfinite(r.waveDeltaJ) && r.waveDeltaJ<=r.budgetJ &&
               candidate.AmplitudeBound()<=.05*pool.depth;
    };
    // Both constraints are convex along the common scale of the whole batch.
    r.gain=r.budgetJ>0?1.:0.;
    if (!trial(r.gain)) {
        double lo=0,hi=r.gain;
        for (int j=0;j<40;++j) {
            const double mid=.5*(lo+hi);
            if (trial(mid)) lo=mid; else hi=mid;
        }
        r.gain=lo;
        if (!trial(lo)) return false;
    }
    for (auto& e:r.events) e.pressureNs*=r.gain;
    for (std::size_t i=0;i<next.size();++i) g.cells[i].water=next[i];
    std::size_t write=0,removed=0;
    for (std::size_t i=0;i<l.state.size();++i) {
        if (removed<order.size() && order[removed]==i) ++removed;
        else l.state[write++]=l.state[i];
    }
    l.state.resize(write);
    l.ResizeWork();
    waves=std::move(candidate);
    out=std::move(r);
    return true;
}
}
