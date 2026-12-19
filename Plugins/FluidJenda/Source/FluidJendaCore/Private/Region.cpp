#include "FluidJenda/Region.h"
#include "FluidJenda/SurfaceExchange.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <utility>

namespace FluidJenda {
WaterView Region::View() const
{
    return {grid.get(),waves?&*waves:nullptr,tank?&*tank:nullptr,id,layer,revision,origin};
}

double Region::Volume() const
{
    if (tank) return tank->WaterVolume();
    double total=grid?grid->Volume():0;
    if (drops) {
        const double d=drops->Spacing();
        total+=drops->Volume()+pending.size()*d*d*d;
    }
    return total;
}

bool Region::ValidDropSite(const LiquidParticle& p) const
{
    if (!grid || !waves || tank || !drops || !drops->nx ||
        !std::isfinite(p.position.SquaredLength()+p.velocity.SquaredLength())) return false;
    const auto lo=drops->Lower(),hi=drops->Upper();
    const double r=.48*drops->Spacing();
    if (p.position.x<lo.x+r || p.position.x>hi.x-r || p.position.y<lo.y+r ||
        p.position.y>hi.y-r || p.position.z<lo.z+r || p.position.z>hi.z-r) return false;
    std::size_t cell;
    double level;
    if (!SurfaceExchange{}.Column(*grid,p.position,cell,level) || p.position.z<level ||
        p.velocity.x!=0 || p.velocity.y!=0 || grid->Material()!=drops->Material()) return false;
    return true;
}

bool Region::CanReceive(const LiquidParticle& p,std::uint64_t due) const
{
    if (!ValidDropSite(p) || !nextId || nextId==UINT64_MAX || revision==UINT64_MAX ||
        due<tick || due==UINT64_MAX || (!pending.empty() && due<pending.back().dueTick) ||
        pending.size()+drops->Particles().size()>=100000) return false;
    for (auto it=pending.rbegin();it!=pending.rend() && it->dueTick==due;++it)
        if (drops->InjectionOverlap(p.position,it->particle.position)) return false;
    if (due==tick) {
        for (const auto& a:drops->Particles())
            if (drops->InjectionOverlap(p.position,a.position)) return false;
    }
    return true;
}

// Codec preflight for a sorted queue. Only simultaneous reservations conflict
// permanently. Active particles may move away before a future reservation.
bool Region::ReservationsSeparated() const
{
    if (pending.size()<2) return true;
    if (!drops) return false;
    std::map<std::array<int,3>,std::vector<Point3>> bins;
    auto due=pending.front().dueTick;
    for (const auto& d:pending) {
        if (d.dueTick!=due) {bins.clear();due=d.dueTick;}
        const auto p=d.particle.position;
        // ValidDropSite and ParticleLiquid::Configure bound the local indices.
        const auto q=(p-drops->Lower())*(1./drops->Spacing());
        const int x=int(q.x),y=int(q.y),z=int(q.z);
        for (int k=z-1;k<=z+1;++k) for (int j=y-1;j<=y+1;++j)
            for (int i=x-1;i<=x+1;++i) {
                const auto it=bins.find({i,j,k});
                if (it!=bins.end()) for (auto other:it->second)
                    if (drops->InjectionOverlap(p,other)) return false;
            }
        bins[{x,y,z}].push_back(p);
    }
    return true;
}

bool Region::DelayPendingFrom(std::uint64_t firstId,std::uint64_t ticks)
{
    if (!ticks || pending.empty() || revision==UINT64_MAX ||
        ticks>=UINT64_MAX-pending.back().dueTick) return false;
    const auto first=std::find_if(pending.begin(),pending.end(),
        [firstId](const PendingDrop& d){return d.id==firstId;});
    if (first==pending.end()) return false;
    for (auto it=first;it!=pending.end();++it) it->dueTick+=ticks;
    ++revision;
    return true;
}

bool Region::QueueDrop(LiquidParticle p,std::uint64_t due)
{
    if (!CanReceive(p,due)) return false;
    pending.push_back({nextId++,due,p});
    ++revision;
    return true;
}

bool Region::QueueRain(double z,std::uint64_t due)
{
    if (!grid || grid->cells.empty() || !randomState) return false;
    auto seed=randomState;
    const auto sample=[&]() {
        seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;
        return .25+.5*double(seed>>11)/9007199254740992.;
    };
    const double x=sample()*grid->nx*grid->dx;
    const double y=sample()*grid->ny*grid->dx;
    if (!QueueDrop({{x,y,grid->cells.front().bed+z},{}},due)) return false;
    randomState=seed;
    return true;
}

bool Region::MoveDropTo(Region& dst,std::uint64_t particleId,std::uint64_t due)
{
    if (&dst==this || map!=dst.map || id==dst.id || !grid || !dst.grid || tank || !waves ||
        !drops || !dst.drops || revision==UINT64_MAX || drops->Material()!=dst.drops->Material() ||
        drops->Spacing()!=dst.drops->Spacing() || grid->time!=dst.grid->time ||
        drops->Time()!=dst.drops->Time() || particleIds.size()!=drops->state.size()) return false;
    const auto it=std::find(particleIds.begin(),particleIds.end(),particleId);
    if (it==particleIds.end()) return false;
    const auto slot=it-particleIds.begin();
    auto p=drops->state[slot];
    p.position=p.position+(origin-dst.origin);
    if (!dst.QueueDrop(p,due)) return false;
    particleIds.erase(it);
    drops->state.erase(drops->state.begin()+slot);
    drops->ResizeWork();
    ++revision;
    return true;
}

bool Region::Step(double dt,bool tow)
{
    if (!(dt>0 && std::isfinite(dt)) || tick==UINT64_MAX || revision==UINT64_MAX ||
        (grid!=nullptr)==tank.has_value() || (tow && !tank)) return false;
    if (tank) {
        if (foam || waves || drops || !tank->Step(dt,tow)) return false;
    } else if (drops) return StepDrops(dt);
    else if (waves) {
        if (SurfaceExchange::Classify(*grid,*waves)!=PoolStatus::Coupled ||
            waves->Time()+dt<=waves->Time()) return false;
        for (const auto& cell:grid->cells)
            if (cell.water.qx!=0 || cell.water.qy!=0) return false;
        if (foam) {
            auto field=*waves;
            Flow next=*grid;
            if (!field.Advance(dt)) return false;
            next.time=field.Time();
            if (!foam->Advance(next,dt)) return false;
            waves=std::move(field);
        } else if (!waves->Advance(dt)) return false;
        grid->time=waves->Time();
    } else {
        const double end=grid->time+dt;
        if (!(end>grid->time && std::isfinite(end))) return false;
        auto trial=std::make_unique<Flow>(*grid);
        if (!trial->Advance(end) || (foam && !foam->Advance(*trial,dt))) return false;
        grid.swap(trial);
    }
    ++tick;++revision;
    return true;
}

bool Region::RestoreSpillway(Region& upper,const Bytes& poolState,const Bytes& upperState,
                              std::uint32_t expectedMap)
{
    Region lower,donor;
    if (&upper==this || !lower.Restore(poolState,expectedMap) || !donor.Restore(upperState,expectedMap) ||
        !lower.grid || !lower.drops || !lower.foam || !lower.waves || !lower.pending.empty() ||
        !donor.grid || donor.drops || donor.waves || donor.foam || !donor.id ||
        lower.inlet!=donor.id || lower.tick!=donor.tick || lower.grid->time!=donor.grid->time ||
        lower.grid->Material()!=donor.grid->Material()) return false;
    *this=std::move(lower);
    upper=std::move(donor);
    return true;
}

bool Region::StepSpillway(Region& upper,const std::vector<Point3>& sites,double dt)
{
    if (!grid || !foam || !drops || !waves || tank || !pending.empty() || !upper.grid ||
        !upper.id || upper.id==id || map!=upper.map || upper.grid->Material()!=grid->Material() ||
        upper.grid->openEast || !upper.grid->sources.empty() || !upper.grid->westFlux.empty() ||
        !upper.grid->westGhost.empty() || !upper.grid->sectionFlux.empty() || upper.tank || upper.drops || upper.foam ||
        upper.waves || (inlet && inlet!=upper.id) || upper.tick!=tick || upper.grid->time!=grid->time ||
        !nextId || upper.revision==UINT64_MAX || sites.size()>=UINT64_MAX-nextId ||
        sites.size()>100000 || particleIds.size()>100000-sites.size() ||
        particleIds.size()!=drops->Particles().size()) return false;
    auto donor=std::make_unique<Flow>(*upper.grid);
    const auto oldInlet=inlet;
    const auto first=nextId;
    std::optional<ParticleLiquid> original;
    if (!sites.empty()) {
        auto launched=*drops;
        ExchangeReceipt receipt;
        if (!SurfaceExchange(upper.origin-origin).Take(*donor,launched,sites,receipt)) return false;
        original=std::move(drops);
        drops=std::move(launched);
        for (std::size_t i=0;i<sites.size();++i) particleIds.push_back(nextId++);
    }
    inlet=upper.id;
    if (!StepDrops(dt)) {
        inlet=oldInlet;
        if (original) {
            drops=std::move(original);
            particleIds.resize(particleIds.size()-sites.size());
            nextId=first;
        }
        return false;
    }
    donor->time=grid->time;
    upper.grid.swap(donor);++upper.tick;++upper.revision;
    return true;
}

bool Region::StepDrops(double dt,std::uint64_t* blockedId)
{
    if (blockedId) *blockedId=0;
    if (!grid || !waves || tank || !drops || tick==UINT64_MAX || revision==UINT64_MAX ||
        drops->Particles().size()!=particleIds.size() || grid->Material()!=drops->Material() ||
        SurfaceExchange::Classify(*grid,*waves)!=PoolStatus::Coupled ||
        std::abs(drops->Time()-grid->time)>1.e-9) return false;
    if (!inlet) for (const auto& cell:grid->cells)
        if (cell.water.qx!=0 || cell.water.qy!=0) return false;
    if (!foam && drops->Particles().empty() && (pending.empty() || pending.front().dueTick>tick)) {
        // Empty particle steps only advance the clock and clear diagnostics.
        auto field=*waves;
        if (!(field.Time()+dt>field.Time()) || !field.Advance(dt) || !drops->Step(dt)) return false;
        grid->time=field.Time();
        waves=std::move(field);
        ++tick;++revision;
        return true;
    }
    auto fluid=*drops;
    auto field=*waves;
    auto ids=particleIds;
    std::size_t consumed=0;
    for (const auto& d:pending) {
        if (d.dueTick>tick) break;
        if (d.dueTick!=tick || !fluid.Inject(d.particle)) {
            if (blockedId) *blockedId=d.id;
            return false;
        }
        ids.push_back(d.id);++consumed;
    }
    if (!fluid.Step(dt) || !field.Advance(dt)) return false;
    SurfaceExchange transfer;
    std::vector<std::size_t> hit;
    for (std::size_t i=0;i<ids.size();++i) {
        const auto& a=fluid.Particles()[i];
        std::size_t cell;
        double level;
        WaveSample s;
        if (!transfer.Column(*grid,a.position,cell,level) ||
            !field.Sample(a.position.x,a.position.y,s)) return false;
        if (a.position.z<=level+s.elevation+fluid.ContactRadius()) {
            if (!inlet && (a.velocity.x!=0 || a.velocity.y!=0)) return false;
            hit.push_back(i);
        }
    }
    if (!hit.empty()) {
        auto trial=std::make_unique<Flow>(*grid);
        trial->time=field.Time();
        std::vector<Point3> velocities;
        if (foam) for (auto i:hit) velocities.push_back(fluid.Particles()[i].velocity);
        ImpactReport report;
        if (!transfer.LandWaves(*trial,fluid,hit,field,report) ||
            report.status!=PoolStatus::Coupled) return false;
        if (foam) {
            std::vector<FoamInput> impulses;
            for (std::size_t k=0;k<report.events.size();++k) {
                const auto& e=report.events[k];
                const auto w=grid->cells[e.cell].water;
                const Point3 u{w.qx/w.h,w.qy/w.h,0};
                const double speed=std::sqrt((velocities[k]-u).SquaredLength());
                double shear=0;
                for (const int offset:{-1,1,-grid->nx,grid->nx}) {
                    const int j=int(e.cell)+offset;
                    if (j<0 || j>=int(grid->cells.size()) ||
                        (std::abs(offset)==1 && j/grid->nx!=int(e.cell)/grid->nx)) continue;
                    const auto a=grid->cells[j].water;
                    shear=std::max(shear,std::hypot(a.qx/a.h-u.x,a.qy/a.h-u.y)/grid->dx);
                }
                const double rate=inlet?e.massKg/(grid->Material().DensityKgM3()*dt):0;
                impulses.push_back({inlet?inlet:ids[e.particle],e.position,
                    .5*e.massKg*e.approach*e.approach,speed,shear,rate});
            }
            if (!foam->Advance(*trial,dt,impulses)) return false;
        }
        std::vector<ImpactEvent> events;
        for (const auto& e:report.events)
            events.push_back({ids[e.particle],tick+1,report.time,e.position,e.massKg,e.pressureNs});
        std::size_t write=0,removed=0;
        for (std::size_t i=0;i<ids.size();++i) {
            if (removed<hit.size() && hit[removed]==i) ++removed;
            else ids[write++]=ids[i];
        }
        ids.resize(write);
        lastEvents.swap(events);
        grid.swap(trial);
    } else if (foam) {
        Flow next=*grid;
        next.time=field.Time();
        if (!foam->Advance(next,dt)) return false;
    }
    grid->time=field.Time();
    drops=std::move(fluid);waves=std::move(field);
    particleIds.swap(ids);
    pending.erase(pending.begin(),pending.begin()+consumed);
    ++tick;++revision;
    return true;
}

bool Region::SetDistance(double distance,bool physics)
{
    if (!(distance>=0 && std::isfinite(distance) && detail.enter>=0 && detail.enter<detail.leave &&
          std::isfinite(detail.leave)) || revision==UINT64_MAX) return false;
    const bool far=detail.distant?distance>detail.enter:distance>=detail.leave;
    bool changed=far!=detail.distant;
    if (physics) {
        // A body tank uses cached coupling weights. Never edit its modes behind its back.
        if (tank || !waves || !waves->Ready() || !grid ||
            detail.farX>detail.nearX || detail.farY>detail.nearY) return false;
        auto p=waves->Pool();
        const int nx=far?detail.farX:detail.nearX,ny=far?detail.farY:detail.nearY;
        if (nx!=p.modesX || ny!=p.modesY) {
            const int oldX=p.modesX,oldY=p.modesY;
            p.modesX=nx;p.modesY=ny;
            SurfaceWaves temp;
            if (!temp.Reset(p)) return false;
            for (int j=0;j<std::min(oldY,ny);++j) for (int i=0;i<std::min(oldX,nx);++i)
                temp.modes[j*nx+i]=waves->modes[j*oldX+i];
            temp.elapsed=waves->Time();
            const double removed=waves->EnergyJ()-temp.EnergyJ();
            if (!(removed>=-1.e-12 && std::isfinite(removed+detail.removedJ))) return false;
            detail.removedJ+=std::max(0.,removed);
            waves=std::move(temp);
            changed=true;
        }
    }
    detail.distant=far;
    if (changed) ++revision;
    return true;
}

bool Region::SurfaceFrame(int nx,int ny,std::vector<double>& heights) const
{
    const auto* field=waves?&*waves:(tank?&tank->Waves():nullptr);
    if (!field || (grid!=nullptr)==tank.has_value() || (tank && waves) ||
        (grid && SurfaceExchange::Classify(*grid,*field)!=PoolStatus::Coupled) ||
        nx<1 || ny<1 || nx>4096 || ny>4096) return false;
    const int stride=detail.RenderStride();
    const double level=origin.z+(grid?grid->cells.front().bed+grid->cells.front().water.h:tank->Read().level);
    if (!std::isfinite(level) || !field->Heights((nx+stride-1)/stride,(ny+stride-1)/stride,heights)) return false;
    for (double& z:heights) z+=level;
    return true;
}

bool Region::ResizeGrid(bool refine)
{
    if (!grid || tank || revision==UINT64_MAX) return false;
    const auto& f=*grid;
    if (f.nx<1 || f.ny<1 || f.cells.size()!=std::size_t(f.nx)*f.ny ||
        !f.westFlux.empty() || !f.westGhost.empty() || !f.sectionFlux.empty() ||
        f.section!=-1 || f.openEast || !f.sources.empty() ||
        (!refine && ((f.nx%2)||(f.ny%2))) ||
        (refine && f.cells.size()>262144) || !(f.dx>0 && std::isfinite(f.dx))) return false;
    const int nx=refine?2*f.nx:f.nx/2,ny=refine?2*f.ny:f.ny/2;
    const double dx=refine?f.dx/2:f.dx*2;
    if (!(dx>0 && std::isfinite(dx))) return false;
    auto next=std::make_unique<Flow>(nx,ny,dx,f.Material());
    next->roughness=f.roughness;next->dry=f.dry;next->time=f.time;next->steps=f.steps;
    next->lastDt=f.lastDt;next->evaluations=f.evaluations;next->retries=f.retries;
    next->added=f.added;next->lost=f.lost;next->crossed=f.crossed;
    next->downstreamLevel=f.downstreamLevel;
    for (const auto& c:f.cells) {
        const auto& w=c.water;
        if (c.solid || c.east!=-1.e100 || c.north!=-1.e100 || c.bed!=f.cells.front().bed ||
            !c.Valid() || !std::isfinite(c.bed+w.h+w.qx+w.qy)) return false;
    }
    for (int y=0;y<ny;++y) for (int x=0;x<nx;++x) {
        auto& dst=next->cells[y*nx+x];
        if (refine) dst=f.cells[(y/2)*f.nx+x/2];
        else {
            dst.bed=f.cells.front().bed;
            for (int j=0;j<2;++j) for (int i=0;i<2;++i) {
                const auto& w=f.cells[(y*2+j)*f.nx+x*2+i].water;
                dst.water.h+=.25*w.h;dst.water.qx+=.25*w.qx;dst.water.qy+=.25*w.qy;
            }
        }
    }
    if (!(std::abs(next->Volume()-f.Volume())<=1.e-9*std::max(1.,f.Volume()))) return false;
    grid.swap(next);++revision;
    return true;
}
}
