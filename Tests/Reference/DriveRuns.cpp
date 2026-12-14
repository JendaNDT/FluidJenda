// Cars do not influence water. Run each wave once and advance all active
// departures after every accepted step, without interpolating between ticks.
#include "Passage.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace Lab;
constexpr int lastStart=600, duration=120;

struct Report {
    std::ofstream trips, wheels, wave;
    explicit Report(const std::filesystem::path& dir)
        : trips(dir/"trips.csv"), wheels(dir/"wheels.csv"), wave(dir/"wave.csv")
    {
        trips << std::setprecision(17)
              << "grid,limit_cm,start_tick,closed,stopped,end_s,end_y_m,peak_m,peak_s,wheel,readings,"
                 "fl_m,fr_m,rl_m,rr_m\n";
        wheels << std::setprecision(17)
               << "grid,limit_cm,start_tick,time_s,y_m,fl_m,fr_m,rl_m,rr_m\n";
        wave << std::setprecision(17)
             << "grid,tick,steps,Q_m3_s,B_m,closed20,closed30,added_m3,stored_m3,out_m3,bank_m\n";
    }

    bool reading(const Channel& c,std::string_view name,double rate,double expected)
    {
        const auto& f=c.field;
        const double stored=f.Volume(), banks=c.BankDepth();
        if (!(banks==0 && std::abs(f.added-expected)<1e-7 &&
              std::abs(stored+f.lost-expected)<1e-7)) return false;
        wave << name << ',' << c.tick << ',' << f.steps << ',' << rate << ',' << c.ford << ','
             << c.routes[0].closed << ',' << c.routes[1].closed << ',' << f.added << ','
             << stored << ',' << f.lost << ',' << banks << '\n';
        return wave.good();
    }

    bool save(Passage& p,std::string_view name)
    {
        const auto& car=p.car;
        if (car.phase!=Drive::Arrived && car.phase!=Drive::Stopped) return false;
        const int limit=car.profile?30:20;
        trips << name << ',' << limit << ',' << p.departure << ',' << p.closed << ','
              << (car.phase==Drive::Stopped) << ',' << p.last.time << ',' << car.y << ','
              << car.peak << ',' << car.peakTime << ',' << car.wheel << ',' << p.readings;
        for (int k=0;k<4;++k) trips << ',' << p.maxima[k].water[k];
        trips << '\n';
        p.trace.insert(p.trace.end(),p.maxima.begin(),p.maxima.end());
        std::sort(p.trace.begin(),p.trace.end(),[](const auto& a,const auto& b){return a.time<b.time;});
        double previous=-1;
        for (const auto& s:p.trace) {
            if (s.time==previous) continue;
            wheels << name << ',' << limit << ',' << p.departure << ',' << s.time << ',' << s.y;
            for (double h:s.water) wheels << ',' << h;
            wheels << '\n';
            previous=s.time;
        }
        return trips.good() && wheels.good();
    }
};

bool sweep(Report& out,const Hydrograph& q,std::string_view name,int res,
           Channel::Bed bed,Channel::Timing timing)
{
    Channel c(res,Channel::Extent::Crossing,bed,timing);
    std::vector<Passage> runs(2*(lastStart+1));
    double expected=0;
    if (!out.reading(c,name,0,0)) return false;
    for (int t=0;t<lastStart+duration;++t) {
        if (t<=lastStart) for (int profile=0;profile<2;++profile)
            if (!runs[2*t+profile].Start(c,profile)) return false;
        const auto begin=runs.begin()+2*std::max(0,t-duration+1);
        const auto end=runs.begin()+2*std::min(lastStart+1,t+1);
        for (auto it=begin;it!=end;++it) it->startY=it->car.y;
        const double rate=t<static_cast<int>(q.size())?q[t]:0;
        expected+=rate*.1;
        if (!c.Tick(rate,[&](const Channel& state) {
            for (auto it=begin;it!=end;++it)
                if (it->car.phase==Drive::Moving && !it->Advance(state)) return false;
            return true;
        }) || !out.reading(c,name,rate,expected)) return false;
        if (t>=duration-1) for (int p=0;p<2;++p)
            if (!out.save(runs[2*(t-duration+1)+p],name)) return false;
    }
    out.trips.flush(); out.wheels.flush(); out.wave.flush();
    std::cerr << name << ": " << runs.size() << " drives, " << c.field.steps << " steps\n";
    return out.trips && out.wheels && out.wave;
}
}

int main(int argc,char** argv)
{
    const bool fixed=argc>1 && std::string_view(argv[1])=="--fixed";
    if (argc!=(fixed?3:2)) { std::cerr << "Usage: DriveRuns [--fixed] directory\n"; return 2; }
    const std::filesystem::path dir(argv[argc-1]);
    std::filesystem::create_directories(dir);
    Report out(dir);
    Hydrograph q{};
    const auto clock=fixed?Channel::Timing::Fixed4ms:Channel::Timing::Adaptive;
    return RecordPulse(q) &&
           sweep(out,q,"coarse",4,Channel::Bed::Native,clock) &&
           sweep(out,q,"parent",8,Channel::Bed::Parent25,clock) &&
           sweep(out,q,"fine",8,Channel::Bed::Native,clock)?0:1;
}
