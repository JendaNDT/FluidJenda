// Full 128 x 64 m valley. Concurrent passive departures share the water solve.
// The forecast reads cross sections. Each control drive samples the live field.
#include "Forecast.h"
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace Lab;
constexpr int Last=600;
constexpr int Horizon=RouteForecast::Horizon;

struct Departure {
    int start;
    RouteForecast forecast;
    Drive cars[2];
    bool closed[2]{};
    double initialY[2]{};

    bool Begin(const Valley& v,const TrackFrame& frame)
    {
        start=v.tick;
        if (!forecast.Start(start,frame)) return false;
        for (int p=0;p<2;++p) {
            closed[p]=v.routes[p][frame.route].closed;
            auto& car=cars[p];
            car={Drive::Moving,frame.route,p,Drive::Start,0,v.field.time,0};
            if (!v.CheckWheels(car)) return false;
            initialY[p]=car.y;
        }
        return true;
    }

    bool Step(const Valley& v,const TrackFrame& frame)
    {
        if (!forecast.Push(frame)) return false;
        const double end=(v.tick+1)*.1;
        for (int p=0;p<2;++p) {
            auto& car=cars[p];
            if (!car.Advance(initialY[p],v.tick*.1,end,v.field.time,v.field.dx,
                             [&]() { return v.CheckWheels(car); })) return false;
            if (v.field.time==end) initialY[p]=car.y;
        }
        return true;
    }

    bool Write(std::ostream& out,const Valley& v,std::string_view scenario) const
    {
        if (!forecast.Ready() || v.tick!=start+Horizon) return false;
        for (int p=0;p<2;++p) {
            const auto& actual=cars[p];
            const auto& prediction=forecast.result[p];
            const auto& expected=prediction.car;
            const double end=actual.phase==Drive::Stopped?actual.peakTime:v.field.time;
            if (actual.phase==Drive::Moving || actual.phase!=expected.phase ||
                actual.peak!=expected.peak || actual.peakTime!=expected.peakTime ||
                actual.wheel!=expected.wheel || actual.y!=expected.y || end!=prediction.endTime) {
                std::cerr << "Forecast mismatch at " << scenario << ' ' << v.field.dx << ' '
                          << start << ' ' << actual.route << ' ' << p << '\n';
                return false;
            }
            out << scenario << ',' << v.field.dx << ',' << start << ',' << (actual.route?'C':'B')
                << ',' << (p?30:20) << ',' << closed[p] << ',' << (expected.phase==Drive::Stopped)
                << ',' << (actual.phase==Drive::Stopped) << ',' << end << ',' << actual.y
                << ',' << actual.peak << ',' << actual.peakTime << ',' << actual.wheel << '\n';
        }
        return out.good();
    }
};

bool sweep(std::ostream& out,std::string_view scenario,int resolution)
{
    Valley v(resolution);
    if (scenario=="pulse20") v.Pulse();
    if (scenario=="breach") v.Breach();
    std::deque<Departure> pending[2];
    TrackFrame frame;
    for (int t=0;t<Last+Horizon;++t) {
        if (v.tick!=t || v.field.time!=t*.1) return false;
        if (t<=Last) for (int r=0;r<2;++r) {
            if (!frame.Capture(v.field,0,0,r) || !pending[r].emplace_back().Begin(v,frame))
                return false;
        }
        if (!v.Tick([&](const FluidJenda::Flow& water) {
                for (int r=0;r<2;++r) {
                    if (!frame.Capture(water,0,0,r)) return false;
                    for (auto& d:pending[r]) if (!d.Step(v,frame)) return false;
                }
                return true;
            })) return false;
        if (!(std::abs(v.field.Volume()+v.field.lost-v.initial)<1e-7)) return false;
        if (v.tick>=Horizon) for (auto& queue:pending) {
            if (queue.empty() || !queue.front().Write(out,v,scenario)) return false;
            queue.pop_front();
        }
    }
    out.flush();
    std::cerr << scenario << ' ' << v.field.dx << " m: " << 4*(Last+1)
              << " journeys matched, " << v.field.steps << " water steps\n";
    return out.good() && pending[0].empty() && pending[1].empty();
}
}

int main(int argc,char** argv)
{
    if (argc!=2) { std::cerr << "Usage: ReliabilityRuns journeys.csv\n"; return 2; }
    std::ofstream out(argv[1]);
    out << std::setprecision(17)
        << "case,dx_m,start_tick,route,limit_cm,closed,forecast_stopped,stopped,end_s,end_y_m,"
           "peak_m,peak_s,wheel\n";
    for (auto scenario:{"pulse20","breach","closed"})
        for (int res:{1,2,4})
            if (!out || !sweep(out,scenario,res)) return 1;
    return 0;
}
