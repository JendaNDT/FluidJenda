#include "Profiles.h"
#include "UniformValley.h"
#include "WaveTrips.h"
#include <chrono>
#include <iostream>
#include <string_view>

namespace
{
using namespace Wave;
using Clock=std::chrono::steady_clock;

bool run(const std::filesystem::path& dest,bool fixed)
{
    std::filesystem::create_directories(dest);
    UniformValley valley;
    Flow& f=valley.field;
    const double initial=valley.parent.initial;
    if (!(std::abs(initial-f.Volume())<1.e-7)) return false;
    Profiles profiles(8,West,0);
    Trips trips;
    std::ofstream cuts(dest/"profiles.csv"),ticks(dest/"wave.csv"),steps(dest/"clock.csv");
    cuts << std::setprecision(17)
         << "tick,x_m,axis_y_m,in_m3,out_m3,stored_m3,area_m2,lower_m,axis_m,upper_m\n";
    ticks << std::setprecision(17)
          << "tick,steps,retries,initial_m3,west_m3,in_m3,stored_m3,lost_m3,depth_m,seconds\n";
    steps << std::setprecision(17)
          << "interval,step,end_s,dt_s,width_m,crest_m,dam_m3_s,dam_m3,lost_m3\n";
    if (!cuts || !ticks || !steps) return false;
    Clock::duration elapsed{};
    for (int t=0;t<=Bypass::Last+Bypass::Duration/Bypass::PerTick;++t) {
        const double end=t*.1;
        while (f.time<end) {
            const auto before=Clock::now();
            valley.updateBreach();
            elapsed+=Clock::now()-before;
            int open=0;
            const double level=f.cells[(f.ny/2)*f.nx+f.section-1].east;
            for (int j=0;j<f.ny;++j) {
                const double crest=f.cells[j*f.nx+f.section-1].east;
                if (crest<3) {
                    if (crest!=level) return false;
                    ++open;
                }
            }
            if (!profiles.sample(f)) return false;
            const double rate=profiles.rates[West-1],prev=f.crossed;
            const auto start=Clock::now();
            const double target=fixed?fixedTarget(f.steps+1):end;
            if (!f.Step(target) || (fixed && !onSchedule(f))) return false;
            elapsed+=Clock::now()-start;
            if (!(std::abs(f.crossed-prev-rate*f.lastDt)<1.e-9) ||
                !profiles.accept(f.lastDt) || !trips.observe(f,0)) return false;
            steps << t << ',' << f.steps << ',' << f.time << ',' << f.lastDt << ','
                  << open*f.dx << ',' << level << ',' << rate << ',' << f.crossed << ',' << f.lost << '\n';
        }
        double up=0,down=0,depth=0;
        for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i)
            (i<f.section?up:down)+=f.cells[j*f.nx+i].water.h*f.dx*f.dx;
        for (int j=0;j<2;++j) for (int i=0;i<2;++i)
            depth+=.25*f.cells[(93*2+j)*f.nx+101*8+i].water.h;
        if (f.added!=0 || !(std::abs(up+f.crossed-initial)<1.e-7 &&
            std::abs(down+f.lost-f.crossed)<1.e-7 && std::abs(up+down+f.lost-initial)<1.e-7) ||
            !profiles.snapshot(f,t,f.crossed,cuts)) return false;
        ticks << t << ',' << f.steps << ',' << f.retries << ',' << initial << ',' << up << ','
              << f.crossed << ',' << down << ',' << f.lost << ',' << depth << ','
              << std::chrono::duration<double>(elapsed).count() << '\n';
        if (t%50==0) {
            if (!ticks.flush() || !steps.flush() || !cuts.flush()) return false;
            std::cerr << "Uniform " << f.time << " s, " << f.steps << " steps\n";
        }
    }
    return ticks.flush() && steps.flush() && cuts.flush() && trips.write(dest);
}
}

int main(int argc,char** argv)
{
    const bool fixed=argc==3 && std::string_view(argv[1])=="--fixed";
    if (!fixed && argc!=2) return 2;
    return run(argv[fixed?2:1],fixed)?0:1;
}
