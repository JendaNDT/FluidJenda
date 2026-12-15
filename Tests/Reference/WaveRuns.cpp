#include "Profiles.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace Bypass;
using FluidJenda::Flow;
using Path=std::filesystem::path;

bool record(const Path& folder)
{
    Lab::Valley source(4);
    auto& f=source.field;
    f.sectionFlux.resize(f.ny);
    source.Breach();
    std::ofstream steps(folder/"steps.csv"),faces(folder/"faces.csv");
    steps << std::setprecision(17) << "step,end_s,dt_s,faces,net_m3,out_m3\n";
    faces << std::setprecision(17) << "step,row,volume_m2_s,normal_m3_s2,tangent_m3_s2\n";
    double volume=0;
    while (source.tick<Last+Duration/PerTick) {
        if (!source.Tick([&](const Flow& state) {
            int count=0;
            for (int j=0;j<state.ny;++j) {
                const auto& q=state.sectionFlux[j];
                if (!q.active) continue;
                faces << state.steps << ',' << j << ',' << q.volume << ',' << q.normal << ','
                      << q.tangent << '\n';
                volume+=q.volume*state.dx*state.lastDt;
                ++count;
            }
            steps << state.steps << ',' << state.time << ',' << state.lastDt << ',' << count
                  << ',' << state.crossed << ',' << state.lost << '\n';
            return steps.good() && faces.good() && std::abs(volume-state.crossed)<1e-8;
        })) return false;
        if (!(std::abs(f.Volume()+f.lost-source.initial)<1e-7)) return false;
        if (source.tick%100==0) {
            steps.flush(); faces.flush();
            std::cerr << "source: " << f.time << " s, " << f.steps << " steps\n";
        }
    }
    steps.flush();
    faces.flush();
    return steps.good() && faces.good();
}

using namespace Wave;

// Each observation is at a fixed world position and a fixed time. All
// departures share this passive trace, including after a car would stop.
struct Trips {
    Strip previous,current;
    int index=First*PerTick;
    std::array<std::vector<Sample>,Last-First+1> data;

    bool observe(const Flow& f)
    {
        if (f.time<First*.1) return true;
        if (!current.Capture(f,West)) return false;
        if (previous.res==0) previous=current;
        while (index/(10.*PerTick)<=current.time) {
            const double time=index/(10.*PerTick);
            for (int tick=First;tick<=Last && tick*PerTick<=index;++tick) {
                const int elapsed=index-tick*PerTick;
                if (elapsed>Duration) continue;
                auto& trip=data[tick-First];
                if (elapsed==0) trip.reserve(Duration+1);
                if (static_cast<int>(trip.size())!=elapsed ||
                    !Measure(previous,current,time,elapsed,trip.emplace_back())) return false;
            }
            ++index;
        }
        std::swap(previous,current);
        return true;
    }

    bool write(const Path& folder) const
    {
        std::ofstream out(folder/"wheels.csv");
        out << std::setprecision(17) << "start_tick,elapsed_step,fl_m,fr_m,rl_m,rr_m\n";
        for (int t=First;t<=Last;++t) {
            const auto& trip=data[t-First];
            if (trip.size()!=Duration+1) return false;
            for (int i=0;i<=Duration;++i) {
                out << t << ',' << i;
                for (const auto& wheel:trip[i]) out << ',' << wheel[2];
                out << '\n';
            }
        }
        out.flush();
        return out.good();
    }
};

bool replay(const Path& folder,int res,bool matched)
{
    const Path dest=folder/(matched?"matched":res==4?"coarse":"fine");
    std::filesystem::create_directories(dest);
    std::ifstream steps(folder/"steps.csv"),faces(folder/"faces.csv"),clock;
    std::ofstream ticks(dest/"wave.csv"),times(dest/"clock.csv");
    std::string header;
    if (!std::getline(steps,header) || header!="step,end_s,dt_s,faces,net_m3,out_m3" ||
        !std::getline(faces,header) || header!="step,row,volume_m2_s,normal_m3_s2,tangent_m3_s2") return false;
    if (matched) {
        clock.open(folder/"fine/clock.csv");
        if (!std::getline(clock,header) || header!="interval,end_s") return false;
    }
    Flow f(Width*res,Height*res,1./res);
    if (!channel(f,res)) return false;
    const bool measure=matched || res==8;
    Profiles profiles(res);
    std::ofstream cuts;
    if (measure) {
        cuts.open(dest/"profiles.csv");
        cuts << std::setprecision(17)
             << "tick,x_m,axis_y_m,in_m3,out_m3,stored_m3,area_m2,lower_m,axis_m,upper_m\n";
        if (!cuts) return false;
    }
    Trips trips;
    Interval input;
    Audit audit;
    int sequence=0;
    times << std::setprecision(17) << "interval,end_s\n";
    ticks << std::setprecision(17)
          << "tick,interval,steps,retries,in_m3,x_m4_s,y_m4_s,err_m3,err_x_m4_s,err_y_m4_s,"
             "stored_m3,lost_m3,source_out_m3,depth_m\n";
    for (int t=0;t<=Last+Duration/PerTick;++t) {
        const double end=t*.1;
        while (f.time<end) {
            if (!input.read(steps,faces,++sequence,f.time) || input.end>end) return false;
            input.impose(f);
            while (f.time<input.end) {
                double target=input.end;
                int interval=0;
                if (matched && (!row(clock,interval,target) || interval!=sequence ||
                                !(target>f.time && target<=input.end))) return false;
                const auto before=f.steps;
                do {
                    if (measure && !profiles.sample(f)) return false;
                    if (!f.Step(target) || !trips.observe(f)) {
                        std::cerr << "invalid replay at " << f.time << ", cell " << f.badCell << '\n';
                        return false;
                    }
                    audit.accept(f);
                    if (measure && !profiles.accept(f.lastDt)) return false;
                    times << sequence << ',' << f.time << '\n';
                } while (f.time<target);
                // Reject extra subdivisions on the common time grid.
                if (matched && (f.steps!=before+1 || f.time!=target)) return false;
            }
            if (!audit.check(input)) return false;
        }
        if (measure && !profiles.snapshot(f,t,audit.actual.water,cuts)) return false;
        const double volume=f.Volume();
        if (!(std::abs(volume+f.lost-audit.actual.water)<1e-7)) return false;
        // The aligned 25 cm patch under the right-front wheel at
        // (101.20, 23.38) m. Report raw water depth, before deck clipping.
        const int width=res/4;
        double depth=0;
        for (int j=0;j<width;++j) for (int i=0;i<width;++i)
            depth+=f.cells[(93*width+j)*f.nx+(101-West)*res+i].water.h/(width*width);
        ticks << t << ',' << sequence << ',' << f.steps << ',' << f.retries << ','
              << audit.actual.water << ',' << audit.actual.x << ',' << audit.actual.y << ','
              << audit.errors.water << ',' << audit.errors.x << ',' << audit.errors.y << ','
              << volume << ',' << f.lost << ',' << input.lost << ',' << depth << '\n';
        if (t%50==0) {
            ticks.flush(); times.flush();
            std::cerr << dest << ' ' << f.time << " s, " << f.steps << " steps\n";
        }
    }
    if (measure && !cuts.flush()) return false;
    ticks.flush(); times.flush();
    return ticks.good() && times.good() && (steps>>std::ws).eof() && (faces>>std::ws).eof()
           && (!matched || (clock>>std::ws).eof()) && trips.write(dest);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const std::string_view mode=argv[1];
    if (mode=="record") {
        std::filesystem::create_directories(argv[2]);
        return record(argv[2])?0:1;
    }
    if (mode!="coarse" && mode!="fine" && mode!="matched") return 2;
    return replay(argv[2],mode=="fine"?8:4,mode=="matched")?0:1;
}
