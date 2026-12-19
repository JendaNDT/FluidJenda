#pragma once
#include "FluidJenda/WaterView.h"
#include "FluidJenda/Aeration.h"
#include <memory>
#include <optional>

namespace FluidJenda {

struct PendingDrop {
    std::uint64_t id=0, dueTick=0;
    LiquidParticle particle{};
};
struct ImpactEvent {
    std::uint64_t id=0,tick=0;
    double time=0;
    Point3 position{};
    double mass=0,pressure=0;
};

struct RegionDetail {
    bool distant=false;
    int nearX=48,nearY=32,farX=24,farY=16;
    double enter=30,leave=40,removedJ=0;
    int RenderStride() const { return distant?2:1; }
    int EffectPeriod() const { return distant?4:1; }
};

// A single owner of water. Either Flow with optional waves and drops,
// or the v59 body tank with its own surface. Particle coordinates are local.
// The map key must change when geometry or external boundary rules change.
class FLUIDJENDACORE_API Region {
public:
    using Bytes=std::vector<std::uint8_t>;
    std::uint32_t map=1,id=0,layer=0;
    std::uint64_t revision=0,tick=0,nextId=1,randomState=1;
    Point3 origin{};
    RegionDetail detail;
    std::unique_ptr<Flow> grid;
    std::optional<SurfaceWaves> waves;
    std::optional<ParticleLiquid> drops;
    std::optional<BodyTank> tank;
    std::optional<Aeration> foam;
    std::uint32_t inlet=0; // the upstream region for a prescribed stream
    std::vector<std::uint64_t> particleIds; // same order as drops
    std::vector<PendingDrop> pending;
    std::vector<ImpactEvent> lastEvents; // last committed batch, not a replay queue

    WaterView View() const;
    double Volume() const;
    // Check an immediate reservation, or one for a specified future tick.
    bool CanReceive(const LiquidParticle& particle) const { return CanReceive(particle,tick); }
    bool CanReceive(const LiquidParticle& particle,std::uint64_t dueTick) const;
    bool QueueDrop(LiquidParticle p,std::uint64_t dueTick);
    // A previous flight can still occupy a site when a later reservation comes due.
    // Postpone the blocked drop and its successors, preserving order, IDs and mass.
    bool DelayPendingFrom(std::uint64_t firstId,std::uint64_t ticks);
    // Uniform, reproducible XY within the central half of the receiving pool.
    bool QueueRain(double heightAboveBed,std::uint64_t dueTick);
    // Stable source ID. The destination assigns its own ID, once, on acceptance.
    bool MoveDropTo(Region& destination,std::uint64_t particleId,std::uint64_t dueTick);
    bool Step(double dt,bool tow=false);
    // Closed, flat receiving pool. No external forcing. Commits once per tick.
    bool StepDrops(double dt,std::uint64_t* blockedId=nullptr);
    // Prescribed reservoir velocity, flat receiving pool. The emitter supplies
    // sampling sites in the receiving frame. Both regions commit together.
    bool RestoreSpillway(Region& upper,const Bytes& poolState,const Bytes& upperState,
                         std::uint32_t expectedMap);
    bool StepSpillway(Region& upper,const std::vector<Point3>& sites,double dt);
    bool SetDistance(double metres,bool physics=false);
    // Absolute heights at cell centres. Render density is independent of physics.
    bool SurfaceFrame(int nearX,int nearY,std::vector<double>& heights) const;
    bool EffectsDue() const { return tick%detail.EffectPeriod()==0; }
    // Coarsen/refine a flat unobstructed Flow by exactly two, at fixed extent.
    bool ResizeGrid(bool refine);
    [[nodiscard]] Bytes Save() const;
    bool Restore(const Bytes& bytes,std::uint32_t expectedMap);
private:
    friend class RegionCodec;
    bool ValidDropSite(const LiquidParticle& particle) const;
    bool ReservationsSeparated() const;
};
}
