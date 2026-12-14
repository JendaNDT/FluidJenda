// Forecast every 0.1 s without reading any observed drives. All overlapping
// predictions share the same future forcing and passive vehicle model.
#include "Channel.h"
#include "Forecast.h"
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace Lab;
bool sweep(std::ostream& out,const Hydrograph& inflow,std::string_view grid,int res,
           Channel::Bed bed,Channel::Timing timing)
{
    const Channel origin(res,Channel::Extent::Crossing,bed,timing);
    Channel future=origin;
    std::deque<TrackFrame> window(1);
    auto capture=[&](const Channel& state) {
        return window.back().Capture(state.field,Channel::West,state.top,0);
    };
    if (!capture(future)) return false;
    double expected=0;
    for (int start=0;start<=600;++start) {
        while (future.tick<start+RouteForecast::Horizon) {
            const double rate=future.tick<static_cast<int>(inflow.size())?inflow[future.tick]:0;
            expected+=rate*.1;
            if (!future.Tick(rate,[&](const Channel& state) {
                    window.emplace_back();
                    return capture(state);
                })) return false;
            const auto& f=future.field;
            if (future.BankDepth()!=0 || !(std::abs(f.added-expected)<1e-7 &&
                std::abs(f.Volume()+f.lost-expected)<1e-7)) return false;
        }
        RouteForecast forecast;
        if (window.empty() || !forecast.Start(start,window.front())) return false;
        for (std::size_t i=1;i<window.size();++i)
            if (!forecast.Push(window[i])) return false;
        if (!forecast.Ready()) return false;
        for (const auto& r:forecast.result) {
            const auto& d=r.car;
            out << grid << ',' << (d.profile?30:20) << ',' << start << ','
                << (d.phase==Drive::Stopped) << ',' << r.endTime << ',' << d.y << ','
                << d.peak << ',' << d.peakTime << ',' << d.wheel;
            for (double h:r.maxima) out << ',' << h;
            for (double h:r.peakSample) out << ',' << h;
            out << '\n';
        }
        while (!window.empty() && window.front().time<(start+1)*.1) window.pop_front();
    }
    out.flush();
    std::cerr << grid << ": 1202 predictions, " << future.field.steps << " actual water steps\n";
    return out.good() && origin.tick==0 && origin.field.Volume()==0;
}
}

int main(int argc,char** argv)
{
    const bool fixed=argc>1 && std::string_view(argv[1])=="--fixed";
    if (argc!=(fixed?3:2)) { std::cerr << "Usage: ForecastRuns [--fixed] predictions.csv\n"; return 2; }
    std::ofstream out(argv[argc-1]);
    out << std::setprecision(17)
        << "grid,limit_cm,start_tick,stopped,end_s,end_y_m,peak_m,peak_s,wheel,fl_m,fr_m,rl_m,rr_m,"
           "at_fl_m,at_fr_m,at_rl_m,at_rr_m\n";
    Hydrograph q{};
    const auto clock=fixed?Channel::Timing::Fixed4ms:Channel::Timing::Adaptive;
    return out && RecordPulse(q) &&
           sweep(out,q,"coarse",4,Channel::Bed::Native,clock) &&
           sweep(out,q,"parent",8,Channel::Bed::Parent25,clock) &&
           sweep(out,q,"fine",8,Channel::Bed::Native,clock)?0:1;
}
