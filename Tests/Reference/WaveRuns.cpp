#include "Profiles.h"
#include "ReturnFlow.h"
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

// A second recording uses the very same 25 cm solution and time grid
// as the baseline, but samples the Riemann flux four metres downstream.
struct Recorder {
    std::ofstream steps,faces;
    double volume=0;

    void open(const Path& folder,Flow& f,int column)
    {
        std::filesystem::create_directories(folder);
        f.section=column;
        f.sectionFlux.resize(f.ny);
        steps.open(folder/"steps.csv");
        faces.open(folder/"faces.csv");
        steps << std::setprecision(17) << "step,end_s,dt_s,faces,net_m3,out_m3\n";
        faces << std::setprecision(17) << "step,row,volume_m2_s,normal_m3_s2,tangent_m3_s2\n";
    }

    bool write(const Flow& state)
    {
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
    }

    bool finish() {return steps.flush() && faces.flush();}
};

bool record(const Path& folder)
{
    Lab::Valley source(4);
    auto& f=source.field;
    Recorder recorder;
    recorder.open(folder,f,f.section);
    source.Breach();
    while (source.tick<Last+Duration/PerTick) {
        if (!source.Tick([&](const Flow& state) {return recorder.write(state);})) return false;
        if (!(std::abs(f.Volume()+f.lost-source.initial)<1e-7)) return false;
        if (source.tick%100==0)
            std::cerr << "source: " << f.time << " s, " << f.steps << " steps\n";
    }
    return recorder.finish();
}

using namespace Wave;

// Each observation is at a fixed world position and a fixed time. All
// departures share this passive trace, including after a car would stop.
struct Trips {
    Strip previous,current;
    int index=First*PerTick;
    std::array<std::vector<Sample>,Last-First+1> data;

    bool observe(const Flow& f,int west)
    {
        if (f.time<First*.1) return true;
        if (!current.Capture(f,west)) return false;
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

bool replay(const Path& root,std::string_view mode)
{
    const bool cut=mode=="cut";
    const bool clockControl=mode=="shift-clock";
    const bool shifted=mode=="shift-control" || mode=="shift-fine";
    const bool matched=mode=="matched" || cut;
    const int res=mode=="fine" || mode=="shift-fine" || clockControl?8:4;
    const int west=shifted?Shifted:West;
    const Path folder=shifted?root/"shift":root;
    const Path dest=folder/(cut?"shift/source":clockControl?"shift/clock":
                            mode=="shift-control"?"control":res==8?"fine":matched?"matched":"coarse");
    std::filesystem::create_directories(dest);
    std::ifstream steps(folder/"steps.csv"),faces(folder/"faces.csv"),clock;
    std::ofstream ticks(dest/"wave.csv"),times(dest/"clock.csv");
    std::string header;
    if (!std::getline(steps,header) || header!="step,end_s,dt_s,faces,net_m3,out_m3" ||
        !std::getline(faces,header) || header!="step,row,volume_m2_s,normal_m3_s2,tangent_m3_s2") return false;
    if (matched || clockControl) {
        clock.open(folder/(clockControl?"shift/fine/clock.csv":"fine/clock.csv"));
        if (!std::getline(clock,header) || header!="interval,end_s") return false;
    }
    Flow f((Lab::Valley::Width-west)*res,Height*res,1./res);
    if (!channel(f,res,west)) return false;
    Recorder recorder;
    if (cut) recorder.open(folder/"shift",f,(Shifted-West)*res);
    const bool measure=mode!="coarse";
    Profiles profiles(res,west);
    std::ofstream cuts,returns;
    if (shifted && res==8) {
        returns.open(dest/"returns.csv");
        returns << std::setprecision(17) << "step,from_row,to_row,volume_m3\n";
    }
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
            if (!input.read(steps,faces,++sequence,f.time,west) || input.end>end) return false;
            input.impose(f);
            if (shifted && res==8 && !routeReturns(f,input,returns)) {
                std::cerr << "Unresolved westward flux at " << f.time << '\n';
                return false;
            }
            while (f.time<input.end) {
                double target=input.end;
                int interval=0;
                // Shifted steps subdivide the original clock. On the original
                // domain only the end times agree, not the source indices.
                if (matched || clockControl) {
                    if (!row(clock,interval,target) || (matched && interval!=sequence) ||
                        !(target>f.time && target<=input.end)) return false;
                }
                const auto before=f.steps;
                do {
                    if (measure && !profiles.sample(f)) return false;
                    if (!f.Step(target) || !trips.observe(f,west)) {
                        std::cerr << "invalid replay at " << f.time << ", cell " << f.badCell << '\n';
                        return false;
                    }
                    if (cut && !recorder.write(f)) return false;
                    audit.accept(f);
                    if (measure && !profiles.accept(f.lastDt)) return false;
                    times << sequence << ',' << f.time << '\n';
                } while (f.time<target);
                // Reject extra subdivisions on the common time grid.
                if (matched && (f.steps!=before+1 || f.time!=target)) return false;
            }
            if (!audit.check(input)) return false;
        }
        if (measure && !profiles.snapshot(f,t,audit.actual.water,cuts,audit.reverse)) return false;
        const double volume=f.Volume(),east=f.lost-audit.reverse;
        if (!(east>=-1e-8 && std::abs(f.added-audit.reverse-audit.actual.water)<1e-7)) return false;
        if (!(std::abs(volume+east-audit.actual.water)<1e-7)) return false;
        // The aligned 25 cm patch under the right-front wheel at
        // (101.20, 23.38) m. Report raw water depth, before deck clipping.
        const int width=res/4;
        double depth=0;
        for (int j=0;j<width;++j) for (int i=0;i<width;++i)
            depth+=f.cells[(93*width+j)*f.nx+(101-west)*res+i].water.h/(width*width);
        ticks << t << ',' << sequence << ',' << f.steps << ',' << f.retries << ','
              << audit.actual.water << ',' << audit.actual.x << ',' << audit.actual.y << ','
              << audit.errors.water << ',' << audit.errors.x << ',' << audit.errors.y << ','
              << volume << ',' << east << ',' << input.lost << ',' << depth << '\n';
        if (t%50==0) {
            ticks.flush(); times.flush();
            std::cerr << dest << ' ' << f.time << " s, " << f.steps << " steps\n";
        }
    }
    if (shifted && res==8 && !returns.flush()) return false;
    if (cut && !recorder.finish()) return false;
    if (measure && !cuts.flush()) return false;
    ticks.flush(); times.flush();
    return ticks.good() && times.good() && (steps>>std::ws).eof() && (faces>>std::ws).eof()
           && ((!matched && !clockControl) || (clock>>std::ws).eof()) && trips.write(dest);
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
    if (mode!="coarse" && mode!="fine" && mode!="matched" && mode!="cut" &&
        mode!="shift-control" && mode!="shift-fine" && mode!="shift-clock") return 2;
    return replay(argv[2],mode)?0:1;
}
