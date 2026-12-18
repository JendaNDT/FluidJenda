#include "FluidJenda/SurfaceExchange.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace FluidJenda {
namespace {
struct Batch {
    std::size_t count=0;
    Point3 momentum{};
    State proposed{};
};
bool finitePoint(Point3 p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
bool ready(const Flow& grid,const ParticleLiquid& liquid)
{
    return FluidInteraction{grid.Material(),liquid.Material()}.CanTransfer() &&
           std::isfinite(grid.time) && grid.time>=0 &&
           std::abs(grid.time-liquid.Time())<=1.e-9 &&
           std::isfinite(grid.dry) && grid.dry>=0;
}
double unit(const ParticleLiquid& liquid)
{
    const double d=liquid.Spacing();
    return d*d*d;
}
// Reject a transfer smaller than the precision of the destination state.
bool closeChange(double actual,double expected,double scale)
{
    return std::isfinite(actual) && std::isfinite(expected) &&
           std::abs(actual-expected)<=1.e-8*scale;
}
bool propose(const Flow& grid,std::map<std::size_t,Batch>& changes,
             double quantum,bool taking,ExchangeReceipt& receipt)
{
    const double density=grid.Material().DensityKgM3();
    const double area=grid.dx*grid.dx;
    if (!(area>0 && std::isfinite(area))) return false;
    const double sign=taking?-1.:1.;
    for (auto& entry:changes) {
        const auto w=grid.cells[entry.first].water;
        auto& b=entry.second;
        const double volume=quantum*b.count, mass=volume*density;
        const double dh=volume/area;
        if (!finitePoint(b.momentum) || !(dh>0 && std::isfinite(dh))) return false;
        auto& s=b.proposed;
        s.h=w.h+sign*dh;
        // Handle exact exhaustion in spite of the last rounding bit.
        if (taking && std::abs(s.h)<=1.e-13*dh) s.h=0;
        if (s.h<0 || !closeChange((s.h-w.h)*area,sign*volume,volume)) return false;
        if (taking) {
            s.qx=w.qx*(s.h/w.h);
            s.qy=w.qy*(s.h/w.h);
        } else {
            s.qx=w.qx+b.momentum.x/(density*area);
            s.qy=w.qy+b.momentum.y/(density*area);
        }
        if (!closeChange((s.qx-w.qx)*area*density,sign*b.momentum.x,mass+std::abs(b.momentum.x)) ||
            !closeChange((s.qy-w.qy)*area*density,sign*b.momentum.y,mass+std::abs(b.momentum.y))) return false;
        receipt.volume+=volume;
        receipt.massKg+=mass;
        receipt.momentum=receipt.momentum+b.momentum;
    }
    return receipt.massKg>0 && std::isfinite(receipt.massKg) &&
           std::isfinite(receipt.volume) && finitePoint(receipt.momentum);
}
}

bool SurfaceExchange::Column(const Flow& g,Point3 p,std::size_t& index,double& surface) const
{
    if (!finitePoint(p) || !finitePoint(origin) || !(g.dx>0 && std::isfinite(g.dx)) ||
        g.nx<1 || g.ny<1 || g.cells.size()!=static_cast<std::size_t>(g.nx)*g.ny) return false;
    const double x=(p.x-origin.x)/g.dx,y=(p.y-origin.y)/g.dx;
    if (!(x>=0 && x<g.nx && y>=0 && y<g.ny)) return false;
    const std::size_t i=static_cast<std::size_t>(y)*g.nx+static_cast<std::size_t>(x);
    const auto& c=g.cells[i];
    const auto& w=c.water;
    const double z=origin.z+c.bed+w.h;
    if (c.solid || !std::isfinite(z) || !(w.h>=0) || !std::isfinite(w.qx) ||
        !std::isfinite(w.qy) || (w.h==0 && (w.qx!=0 || w.qy!=0))) return false;
    index=i;
    surface=z;
    return true;
}

bool SurfaceExchange::Take(Flow& grid,ParticleLiquid& l,const std::vector<Point3>& sites,
                           ExchangeReceipt& receipt) const
{
    if (!l.nx || !ready(grid,l) || sites.empty() || sites.size()>1000000-l.state.size()) return false;
    const double quantum=unit(l),density=grid.Material().DensityKgM3();
    std::map<std::size_t,Batch> changes;
    std::vector<LiquidParticle> add;
    add.reserve(sites.size());
    for (const Point3 p:sites) {
        std::size_t i;
        double level;
        Point3 test=p;
        if (!Column(grid,p,i,level) || !l.Constrain(test,nullptr) ||
            (test-p).SquaredLength()!=0) return false;
        const auto w=grid.cells[i].water;
        if (w.h<=grid.dry || p.z>level || p.z<origin.z+grid.cells[i].bed) return false;
        const Point3 v{w.qx/w.h,w.qy/w.h,0};
        add.push_back({p,v});
        ++changes[i].count;
    }
    for (auto& entry:changes) {
        auto& b=entry.second;
        const auto w=grid.cells[entry.first].water;
        b.momentum=Point3{w.qx/w.h,w.qy/w.h,0}*(density*quantum*b.count);
    }
    ExchangeReceipt batch;
    if (!propose(grid,changes,quantum,true,batch)) return false;
    // Preflight overlaps with the same spatial hash as the pressure solver.
    // Work buffers are private scratch. No state or clock is published yet.
    const std::size_t original=l.state.size();
    l.next=l.state;
    l.next.insert(l.next.end(),add.begin(),add.end());
    l.link.resize(l.next.size());
    l.work.resize(l.next.size());
    bool valid=l.Neighbours();
    const double limit=.8*l.Spacing();
    for (const auto& pair:l.pairs) {
        if (static_cast<std::size_t>(pair.i)>=original &&
            (l.next[pair.i].position-l.next[pair.j].position).SquaredLength()<limit*limit)
            valid=false;
    }
    if (!valid) { l.ResizeWork();return false; }
    l.state.swap(l.next);
    l.ResizeWork();
    for (const auto& entry:changes) grid.cells[entry.first].water=entry.second.proposed;
    receipt=batch;
    return true;
}

bool SurfaceExchange::Land(Flow& grid,ParticleLiquid& l,const std::vector<std::size_t>& indices,
                           ExchangeReceipt& receipt) const
{
    if (!ready(grid,l) || indices.empty() || indices.size()>l.state.size()) return false;
    const double quantum=unit(l),density=grid.Material().DensityKgM3();
    std::vector<bool> used(l.state.size());
    std::map<std::size_t,Batch> changes;
    for (auto index:indices) {
        if (index>=used.size() || used[index]) return false;
        used[index]=true;
        const auto& a=l.state[index];
        std::size_t i;
        double level;
        if (!Column(grid,a.position,i,level) || a.position.z>level+l.ContactRadius() ||
            a.position.z<origin.z+grid.cells[i].bed-l.ContactRadius()) return false;
        auto& b=changes[i];
        ++b.count;
        b.momentum=b.momentum+a.velocity*(density*quantum);
    }
    ExchangeReceipt batch;
    if (!propose(grid,changes,quantum,false,batch)) return false;
    std::size_t write=0;
    for (std::size_t i=0;i<used.size();++i)
        if (!used[i]) l.state[write++]=l.state[i];
    l.state.resize(write);
    l.ResizeWork();
    for (const auto& entry:changes) grid.cells[entry.first].water=entry.second.proposed;
    receipt=batch;
    return true;
}
}
