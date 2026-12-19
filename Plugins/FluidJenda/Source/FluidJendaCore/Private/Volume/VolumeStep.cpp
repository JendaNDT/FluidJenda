#include "FluidJenda/Volume3D.h"
#include <algorithm>
#include <limits>
#include <tuple>

namespace FluidJenda {

StepResult DomainWorld::TryAdvance(double endTime,const VolumeInputs& inputs,VolumeTrial& trial) const
{
    trial.Discard();
    if (!current || inputs.revision!=revision || revision==std::numeric_limits<std::uint64_t>::max())
        return {StepStatus::Conflict,"missing or stale base"};
    if (!(endTime>current->time && std::isfinite(endTime)))
        return {StepStatus::Invalid,"invalid end time"};
    if (preparing) return {StepStatus::Conflict,"nested advance"};
    if (!inputs.walls.empty()) {
        if (inputs.mode!=VolumeMode::FreeSurface && inputs.mode!=VolumeMode::Dynamics)
            return {StepStatus::Unsupported,"wall probe without projection"};
        if (inputs.walls.size()>ProjectionStats::MaxProbes)
            return {StepStatus::OutOfBudget,"wall probe count"};
        for (const auto& probe:inputs.walls) if (!current->Find(probe.region))
            return {StepStatus::Invalid,"unknown wall probe region",probe.region};
    }
    const auto& motion=inputs.motion;
    for (Point3 v:{motion.velocity,motion.angularVelocity,motion.centre}) {
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z))
            return {StepStatus::Invalid,"nonfinite prescribed motion"};
        if (inputs.mode!=VolumeMode::Advection && (v.x || v.y || v.z))
            return {StepStatus::Unsupported,"prescribed motion outside advection"};
    }
    if ((inputs.mode!=VolumeMode::Dynamics && inputs.mode!=VolumeMode::Timeline &&
         inputs.mode!=VolumeMode::FreeSurface && inputs.mode!=VolumeMode::Advection) ||
        (!inputs.sources.empty() && inputs.mode!=VolumeMode::Dynamics) ||
        (!inputs.gates.empty() && inputs.mode!=VolumeMode::FreeSurface))
        return {StepStatus::Unsupported,"unsupported volume mode or sources"};
    constexpr std::size_t maxSteps=65536;
    if (inputs.markers.size()>maxSteps) return {StepStatus::OutOfBudget,"marker count"};
    for (const auto& marker:inputs.markers) {
        if (!marker.id || !(marker.time>current->time && marker.time<=endTime) ||
            !current->Find(marker.region))
            return {StepStatus::Invalid,"marker outside interval or region",marker.region};
    }

    auto next=std::make_shared<VolumeState>();
    next->events=inputs.markers;
    std::sort(next->events.begin(),next->events.end(),[](const auto& a,const auto& b) {
        return std::tie(a.time,a.id,a.region)<std::tie(b.time,b.id,b.region);
    });
    for (std::size_t i=1;i<next->events.size();++i) {
        const auto& a=next->events[i-1];
        const auto& b=next->events[i];
        if (a.time==b.time && a.id==b.id)
            return {StepStatus::Conflict,"duplicate marker at time",b.region,i};
    }

    const MacGrid* tightest=current->grids.front().get();
    double floorDt=0;
    for (const auto& grid:current->grids) {
        if (grid->StepLimit()<tightest->StepLimit()) tightest=grid.get();
        floorDt=std::max(floorDt,grid->Config().minDt);
    }
    if (!std::isfinite(inputs.maxSubstep) || inputs.maxSubstep<0)
        return {StepStatus::Invalid,"invalid substep cap"};
    const double dt=inputs.maxSubstep>0 ? std::min(inputs.maxSubstep,tightest->StepLimit()) : tightest->StepLimit();
    const auto id=tightest->Config().id;
    if (dt<floorDt) return {StepStatus::RetrySmallerDt,"incompatible step limits",id,0,dt};

    // Split each segment evenly to avoid a microscopic final remainder.
    // Marker times and the requested end are copied exactly, never accumulated.
    std::vector<double> ends;
    double start=current->time;
    for (std::size_t i=0;i<=next->events.size();++i) {
        const double stop=i==next->events.size() ? endTime : next->events[i].time;
        if (stop==start) continue;
        const double span=stop-start;
        // Subtracting two absolute timestamps can move an exact multiple
        // of dt across an integer boundary. Bound slack by both scales.
        const double rounding=8*std::numeric_limits<double>::epsilon()*stop;
        const double upperSlack=std::min(rounding,dt*1e-8);
        const double lowerSlack=std::min(rounding,floorDt*1e-8);
        const double count=std::max(1.,std::ceil((span-upperSlack)/dt));
        if (count>double(maxSteps-ends.size()))
            return {StepStatus::OutOfBudget,"substep count",id,i,dt};
        const double step=span/count;
        if (step<floorDt-lowerSlack)
            return {StepStatus::RetrySmallerDt,"marker spacing below minimum",id,i,step};
        const auto steps=static_cast<std::size_t>(count);
        for (std::size_t s=1;s<=steps;++s) {
            const double t=s==steps ? stop : start+step*double(s);
            const double previous=ends.empty() ? current->time : ends.back();
            if (!(t>previous && t<=stop) || t-previous-dt>upperSlack ||
                t-previous<floorDt-lowerSlack)
                return {StepStatus::Invalid,"unresolvable time boundary",id,i,dt};
            ends.push_back(t);
        }
        start=stop;
    }

    StepResult result{StepStatus::Ready,"",id,std::size_t(-1),dt};
    if (inputs.mode==VolumeMode::Timeline) next->grids=current->grids;
    else {
        auto projection=Project(ends,inputs,*next);
        if (!projection) return projection;
        result.residual=projection.residual;
    }
    next->revision=revision+1;
    next->time=endTime;
    trial.ends=std::move(ends);
    trial.base=current;
    trial.next=std::move(next);
    return result;
}

StepResult DomainWorld::Commit(VolumeTrial& trial)
{
    // Identity also rejects a trial from another world at the same revision.
    if (preparing || !trial.next || trial.base!=current || trial.base->revision!=revision)
        return {StepStatus::Conflict,"stale, foreign or consumed trial"};
    current=trial.next;
    revision=current->revision;
    trial.Discard();
    return {};
}
}
