// Full 128 x 64 m valley. Concurrent passive departures share the water solve.
// The forecast reads cross sections. Each control drive samples the live field.
#include "Forecast.h"
#include <chrono>
#include <deque>
#if defined(__linux__)
#include <sys/resource.h>
#endif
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

// Measure one mesh and one scenario per process so peak RSS belongs to this run.
bool sweep(std::ostream& out,std::string_view scenario,int resolution,std::ostream* metrics=nullptr)
{
    using Clock=std::chrono::steady_clock;
    const auto begin=Clock::now();
    double maxError=0;
    Valley v(resolution);
    if (v.field.dx!=1./resolution || v.field.nx!=128*resolution ||
        v.field.ny!=64*resolution) return false;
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
        const double error=std::abs(v.field.Volume()+v.field.lost-v.initial);
        if (!(error<1e-7)) return false;
        maxError=std::max(maxError,error);
        if (metrics && v.tick%100==0) {
            out.flush();
            std::cerr << scenario << ' ' << v.field.dx << " m: " << v.tick/10
                      << " simulated seconds, " << v.field.steps << " water steps\n";
        }
        if (v.tick>=Horizon) for (auto& queue:pending) {
            if (queue.empty() || !queue.front().Write(out,v,scenario)) return false;
            queue.pop_front();
        }
    }
    out.flush();
    if (metrics) {
        const double seconds=std::chrono::duration<double>(Clock::now()-begin).count();
        *metrics << "case,dx_m,cells,sim_s,steps,retries,initial_m3,out_m3,stored_m3,max_error_m3,seconds,peak_rss_kib\n"
                 << std::setprecision(17) << scenario << ',' << v.field.dx << ',' << v.field.cells.size()
                 << ',' << v.field.time << ',' << v.field.steps << ',' << v.field.retries << ','
                 << v.initial << ',' << v.field.lost << ',' << v.field.Volume() << ',' << maxError << ','
                 << seconds << ',';
#if defined(__linux__)
        rusage usage{};
        if (getrusage(RUSAGE_SELF,&usage)==0) *metrics << usage.ru_maxrss;
#endif
        *metrics << std::endl;
        if (!metrics->good()) return false;
    }
    std::cerr << scenario << ' ' << v.field.dx << " m: " << 4*(Last+1)
              << " journeys matched, " << v.field.steps << " water steps\n";
    return out.good() && pending[0].empty() && pending[1].empty();
}
}

int main(int argc,char** argv)
{
    const bool study=argc==6 && std::string_view(argv[1])=="--grid";
    if (argc!=2 && !study) {
        std::cerr << "Usage: ReliabilityRuns journeys.csv or "
                     "ReliabilityRuns --grid pulse20|breach|closed 4|8 journeys.csv metrics.csv\n";
        return 2;
    }
    const std::string_view mode=study?argv[2]:"", grid=study?argv[3]:"";
    if (study && ((mode!="pulse20" && mode!="breach" && mode!="closed") ||
                  (grid!="4" && grid!="8") || std::string_view(argv[4])==argv[5])) return 2;
    if (!study && std::string_view(argv[1])=="--grid") return 2;
    std::ofstream out(argv[study?4:1]);
    out << std::setprecision(17)
        << "case,dx_m,start_tick,route,limit_cm,closed,forecast_stopped,stopped,end_s,end_y_m,"
           "peak_m,peak_s,wheel\n";
    if (study) {
        std::ofstream metrics(argv[5]);
        return out && metrics && sweep(out,mode,grid=="8"?8:4,&metrics)?0:1;
    }
    for (auto scenario:{"pulse20","breach","closed"})
        for (int res:{1,2,4})
            if (!out || !sweep(out,scenario,res)) return 1;
    return 0;
}
