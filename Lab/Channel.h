#pragma once
#include "Valley.h"
#include <array>
#include <functional>

namespace Lab
{
// The controlled test uses one 20 s hydrograph sampled at 10 Hz. The dam
// is closed during replay. Only the prescribed inflow enters the river.
using Hydrograph = std::array<double,200>;
bool RecordPulse(Hydrograph& rates);
bool SetInflow(FluidJenda::Flow& f, int column, int top, int tick, double rate, int columns=1);

// Independent downstream domain in world metres. The longer domain retains
// the original eastern outlet and adds four metres along both banks.
class Channel {
public:
    static constexpr int West=36, East=96, North=16, South=48;
    static constexpr int Ford=65;
    enum class Extent { Local, Extended, Crossing };
    enum class Bed { Native, Parent25 };
    enum class Timing { Adaptive, Fixed4ms };
    enum class Inlet { FirstColumn, Width25 };
    explicit Channel(int cellsPerMetre, Extent area=Extent::Local, Bed bed=Bed::Native,
                     Timing timing=Timing::Adaptive, Inlet inlet=Inlet::FirstColumn);
    const Timing timing;
    const Inlet inlet;
    const int top;
    FluidJenda::Flow field;
    Closure routes[2];
    double ford=0;
    int tick=0;
    // Called after every accepted solver step, before incrementing tick.
    using Observer=std::function<bool(const Channel&)>;
    bool Tick(double inflow, const Observer& observe={});
    double BankDepth() const;
    // Maximum after averaging fine depths over the original 25 cm footprints.
    double BlockDepth() const;
};
}
