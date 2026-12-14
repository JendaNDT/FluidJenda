#include "Bypass.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace
{
using namespace Bypass;
using Lab::Drive;
using Lab::Valley;

struct Journey {
    // This control follows the existing stopping rule on native solver steps.
    Drive control;
    double startY=Drive::Start;
    // The independent probe keeps going for all twelve seconds.
    std::vector<Sample> samples;
};

bool run(Valley& valley,const std::filesystem::path& folder)
{
    const auto& water=valley.field;
    if (valley.breachStart!=0 || valley.roadCm!=0 || valley.tick>First) return false;
    const auto advance=[&](const Valley::Observer& observe) {
        if (!valley.Tick(observe) || water.time!=valley.tick*.1 ||
            !(std::abs(water.Volume()+water.lost-valley.initial)<1e-7)) return false;
        if (valley.tick%50==0)
            std::cerr << water.dx << " m: " << valley.tick/10 << " s, " << water.steps << " steps\n";
        return true;
    };
    while (valley.tick<First) if (!advance({})) return false;
    Strip previous,current;
    if (!previous.Capture(water)) return false;
    std::array<Journey,Last-First+1> trips;
    auto record=[&](const Strip& a,const Strip& b,int index) {
        const double time=index/(10.*PerTick);
        for (int tick=First;tick<=Last && tick*PerTick<=index;++tick) {
            const int elapsed=index-tick*PerTick;
            if (elapsed>Duration) continue;
            auto& data=trips[tick-First].samples;
            if (static_cast<int>(data.size())!=elapsed ||
                !Measure(a,b,time,elapsed,data.emplace_back())) return false;
        }
        return true;
    };
    int index=First*PerTick;
    if (!record(previous,previous,index++)) return false;
    while (valley.tick<Last+Duration/PerTick) {
        const int tick=valley.tick;
        if (tick<=Last) {
            auto& trip=trips[tick-First];
            trip.samples.reserve(Duration+1);
            trip.control={Drive::Moving,1,0,Drive::Start,0,water.time,0};
            if (!valley.CheckWheels(trip.control)) return false;
        }
        const double end=(tick+1)*.1;
        if (!advance([&](const FluidJenda::Flow& f) {
            if (!current.Capture(f) || current.time<=previous.time) return false;
            while (index/(10.*PerTick)<=current.time)
                if (!record(previous,current,index++)) return false;
            std::swap(previous,current);
            for (auto& trip:trips) {
                auto& car=trip.control;
                if (car.phase!=Drive::Moving) continue;
                if (!car.Advance(trip.startY,tick*.1,end,f.time,f.dx,
                                 [&]() {return valley.CheckWheels(car);})) return false;
                if (f.time==end) trip.startY=car.y;
            }
            return true;
        })) return false;
    }
    const std::string id=water.dx==.25?"250":"125";
    std::ofstream trace(folder/("wheels-"+id+".csv")),controls(folder/("controls-"+id+".csv"));
    controls << std::setprecision(17) << "start_tick,dx_m,stopped,peak_m,peak_s,wheel\n";
    trace << std::setprecision(17) << "start_tick,elapsed_step";
    for (const auto* wheel:{"fl","fr","rl","rr"})
        for (const auto* method:{"cell","linear","area"}) trace << ',' << wheel << '_' << method << "_m";
    trace << '\n';
    for (int tick=First;tick<=Last;++tick) {
        const auto& trip=trips[tick-First];
        const auto& car=trip.control;
        if ((car.phase!=Drive::Stopped && car.phase!=Drive::Arrived) ||
            trip.samples.size()!=Duration+1) return false;
        controls << tick << ',' << water.dx << ',' << (car.phase==Drive::Stopped) << ','
                 << car.peak << ',' << car.peakTime << ',' << car.wheel << '\n';
        int step=0;
        for (const auto& sample:trip.samples) {
            trace << tick << ',' << step++;
            for (const auto& wheel:sample) for (double h:wheel) trace << ',' << h;
            trace << '\n';
        }
    }
    controls.flush();
    trace.flush();
    return controls.good() && trace.good();
}
}

int main(int argc,char** argv)
{
    if (argc!=2) {
        std::cerr << "Usage: BypassRuns output-directory\n";
        return 2;
    }
    std::filesystem::create_directories(argv[1]);
    for (int res:{4,8}) {
        Valley valley(res);
        valley.Breach();
        if (!run(valley,argv[1])) return 1;
    }
    return 0;
}
