#pragma once
#include "Bypass.h"
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace Wave
{
// Build absolute targets from the step number. Retain the exact decimal
// tick convention used by profiles and all previous adaptive measurements.
inline double fixedTarget(std::size_t step)
{
    return step%Bypass::PerTick ? static_cast<double>(step)/(10.*Bypass::PerTick) : static_cast<double>(step/Bypass::PerTick)*.1;
}

inline bool onSchedule(const FluidJenda::Flow& f)
{
    return f.time==fixedTarget(f.steps) && f.retries==0 &&
           std::abs(f.lastDt-1./(10*Bypass::PerTick))<1.e-12;
}

// Each observation is at a fixed world position and a fixed time. All
// departures share this passive trace, including after a car would stop.
struct Trips {
    Bypass::Strip previous,current;
    int index=Bypass::First*Bypass::PerTick;
    std::array<std::vector<Bypass::Sample>,Bypass::Last-Bypass::First+1> data;

    bool observe(const FluidJenda::Flow& f,int west)
    {
        if (f.time<Bypass::First*.1) return true;
        if (!current.Capture(f,west)) return false;
        if (previous.res==0) previous=current;
        while (index/(10.*Bypass::PerTick)<=current.time) {
            const double time=index/(10.*Bypass::PerTick);
            for (int tick=Bypass::First;tick<=Bypass::Last && tick*Bypass::PerTick<=index;++tick) {
                const int elapsed=index-tick*Bypass::PerTick;
                if (elapsed>Bypass::Duration) continue;
                auto& trip=data[tick-Bypass::First];
                if (elapsed==0) trip.reserve(Bypass::Duration+1);
                if (static_cast<int>(trip.size())!=elapsed ||
                    !Bypass::Measure(previous,current,time,elapsed,trip.emplace_back())) return false;
            }
            ++index;
        }
        std::swap(previous,current);
        return true;
    }

    bool write(const std::filesystem::path& folder) const
    {
        std::ofstream out(folder/"wheels.csv");
        out << std::setprecision(17) << "start_tick,elapsed_step,fl_m,fr_m,rl_m,rr_m\n";
        for (int t=Bypass::First;t<=Bypass::Last;++t) {
            const auto& trip=data[t-Bypass::First];
            if (trip.size()!=Bypass::Duration+1) return false;
            for (int i=0;i<=Bypass::Duration;++i) {
                out << t << ',' << i;
                for (const auto& wheel:trip[i]) out << ',' << wheel[2];
                out << '\n';
            }
        }
        out.flush();
        return out.good();
    }
};

}
