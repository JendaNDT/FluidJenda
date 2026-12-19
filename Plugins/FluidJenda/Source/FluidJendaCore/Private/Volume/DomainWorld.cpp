#include "FluidJenda/Volume3D.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace FluidJenda {
namespace {
bool overlap(const VolumeConfig& a,const VolumeConfig& b)
{
    const auto u=a.Upper(),v=b.Upper();
    return a.origin.x<v.x && b.origin.x<u.x &&
           a.origin.y<v.y && b.origin.y<u.y &&
           a.origin.z<v.z && b.origin.z<u.z;
}

int locate(double value,double origin,double dx,int count)
{
    // Match the rounded physical boundaries even at translated origins.
    int lo=0, hi=count;
    while (lo+1<hi) {
        const int mid=lo+(hi-lo)/2;
        if (value<origin+mid*dx) hi=mid;
        else lo=mid;
    }
    return lo;
}
}

const MacGrid* VolumeState::Find(std::uint64_t id) const
{
    for (const auto& grid:grids) if (grid->Config().id==id) return grid.get();
    return nullptr;
}

bool VolumeState::Probe(Point3 position,VolumeProbe& out) const
{
    for (const auto& grid:grids) {
        if (!grid->Contains(position)) continue;
        const auto& c=grid->Config();
        const int i=locate(position.x,c.origin.x,c.dx,c.nx);
        const int j=locate(position.y,c.origin.y,c.dx,c.ny);
        const int k=locate(position.z,c.origin.z,c.dx,c.nz);
        const auto mean=[](const VolumeFace* a,const VolumeFace* b) {
            return .5*a->speed+.5*b->speed;
        };
        const Point3 p=c.origin+Point3{i+.5,j+.5,k+.5}*c.dx;
        const Point3 u{
            mean(grid->Face(MacAxis::X,i,j,k),grid->Face(MacAxis::X,i+1,j,k)),
            mean(grid->Face(MacAxis::Y,i,j,k),grid->Face(MacAxis::Y,i,j+1,k)),
            mean(grid->Face(MacAxis::Z,i,j,k),grid->Face(MacAxis::Z,i,j,k+1))
        };
        out={i,j,k,p,u,*grid->Cell(i,j,k),c.id,revision,time};
        return true;
    }
    return false;
}

DomainWorld::DomainWorld(std::size_t fieldBytes)
    : limit(fieldBytes), used(std::make_shared<std::atomic<std::size_t>>(0)) {}

StepResult DomainWorld::Reset()
{
    if (preparing) return {StepStatus::Conflict,"nested reset"};
    current.reset(); // the next Prepare always receives a new revision
    return {};
}

StepResult DomainWorld::Prepare(const std::vector<VolumeRegion>& regions, double initialTime)
{
    if (!(initialTime>=0 && std::isfinite(initialTime))) return {StepStatus::Invalid,"invalid start time"};
    if (preparing) return {StepStatus::Conflict,"nested prepare"};
    if (regions.empty()) return {StepStatus::Invalid,"empty world"};
    if (regions.size()>1024) return {StepStatus::OutOfBudget,"region count"};
    if (revision==std::numeric_limits<std::uint64_t>::max())
        return {StepStatus::Conflict,"revision exhausted"};

    // Validate the entire set before allocating even the first field.
    std::size_t available=limit-LiveBytes();
    for (std::size_t i=0;i<regions.size();++i) {
        const auto& c=regions[i].config;
        VolumeBudget b;
        if (auto result=MacGrid::Estimate(c,b); !result) return result;
        if (b.bytes>available) return {StepStatus::OutOfBudget,"live field limit",c.id};
        available-=b.bytes;
        for (std::size_t j=0;j<i;++j) {
            const auto& other=regions[j].config;
            if (c.id==other.id || overlap(c,other))
                return {StepStatus::Conflict,"duplicate ID or overlapping boxes",c.id};
        }
    }

    // User-provided seeds may call back into this world. Keep the approved
    // budget and the published revision stable until the full set is ready.
    struct Preparation {
        bool& active;
        explicit Preparation(bool& flag):active(flag) { active=true; }
        ~Preparation() { active=false; }
    } guard(preparing);
    auto state=std::make_shared<VolumeState>();
    state->time=initialTime;
    state->grids.reserve(regions.size());
    auto ordered=regions;
    std::sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b) {
        return a.config.id<b.config.id;
    });
    for (const auto& region:ordered) {
        std::unique_ptr<MacGrid> grid(new MacGrid);
        if (auto result=grid->Build(region); !result) return result;
        const auto bytes=grid->Budget().bytes;
        used->fetch_add(bytes);
        state->grids.emplace_back(grid.release(),[account=used,bytes](const MacGrid* field) {
            delete field;
            account->fetch_sub(bytes);
        });
    }
    state->revision=++revision;
    current=std::move(state);
    return {};
}
}
