#pragma once
#include "FluidJenda/WaterView.h"
#include <array>
#include <cstdint>
#include <vector>

namespace FluidJenda {
class Region;
class ThermalChamber;
enum class SoundKind : std::uint8_t { Drop, Foot, Brook, Fall, Pour, Boil };
struct SoundInput {
    SoundKind kind=SoundKind::Drop;
    std::uint64_t id=0; // unique event ID for contacts, stable emitter ID for loops
    std::uint32_t region=0,layer=0;
    Point3 position{};
    std::int32_t material=1;
    double impulseNs=0,depthM=0,speedMps=0,flowM3s=0,slope=0,turbulence=0;
    double fallM=0,airFraction=0,fill=0,watts=0,occlusion=0;
    std::uint64_t eventTick=0; // 0 means the enclosing frame tick
};
struct SoundListener {
    Point3 position{},right{1,0,0};
    std::uint32_t layer=0;
    std::int32_t material=0;
    double immersionM=0;
    bool validWater=false;
};
struct SoundFrame {
    std::uint64_t world=0,tick=0;
    double time=0,dt=0;
    SoundListener listener;
    std::vector<SoundInput> inputs;
};
struct SoundTuning {
    double gain=1,pitch=1,brightness=1,priority=1;
};
struct SoundConfig {
    std::array<SoundTuning,6> sound{};
    unsigned voices=32;
    double clusterM=.25,on=.025,off=.012,fadeS=.06;
};
struct SoundVoice {
    SoundInput source;
    std::uint64_t serial=0;
    unsigned contacts=1;
    double gain=0,pitch=1,cutoffHz=0,pan=0,age=0,duration=0;
    bool releasing=false;
};
struct SoundReport {
    unsigned started=0,merged=0,skipped=0,duplicates=0,stolen=0;
    double underwater=0;
    bool submerged=false;
};

// Build copied SI inputs on the simulation thread. No pointers to a solver in the mixer.
FLUIDJENDACORE_API SoundListener Listen(const WaterView& view,Point3 position,std::uint32_t layer,
    double time,double maxAge,SurfaceKind mode=SurfaceKind::Base);
FLUIDJENDACORE_API void CollectImpacts(const Region& area,SoundFrame& out);
FLUIDJENDACORE_API void CollectHeat(const ThermalChamber& chamber,std::uint32_t region,
    std::uint32_t layer,Point3 position,SoundFrame& out);
FLUIDJENDACORE_API bool BrookAt(const WaterView& view,Point3 location,double widthM,double slope,
    double previousSpeed,std::uint64_t id,SoundFrame& out);

class FLUIDJENDACORE_API WaterSound {
public:
    static constexpr unsigned Rate=48000;
    bool Configure(const SoundConfig& config);
    void Clear();
    // Exactly one call after each accepted step. Empty inputs fade continuous voices.
    // On load, rebuild ongoing sources without replaying impacts from that tick.
    bool Submit(const SoundFrame& frame,bool restored=false);
    const std::vector<SoundVoice>& Voices() const { return voices; }
    const SoundReport& Report() const { return report; }
    // Consume this frame once. Interleaved stereo, no dependence on display FPS.
    bool Render(std::vector<std::int16_t>& pcm);
private:
    struct Generator {
        std::uint64_t serial=0;
        std::uint32_t seed=1;
        double age=0,gain=0,pan=0,low=0,slow=0,phase=0,ring=0,frequency=0;
        double lowpass=0,rumble=0,chirp=0;
        double Next(const SoundVoice& voice);
    };
    SoundConfig config;
    std::uint64_t world=0,tick=0,serial=0;
    double time=0,fraction=0;
    unsigned samples=0;
    SoundReport report;
    std::vector<SoundVoice> voices;
    std::vector<Generator> generators;
};
}
