#include "Profiles.h"
#include "WaveTrips.h"
#include <chrono>
#include <iostream>
#include <string_view>

namespace
{
using namespace Wave;
using Path=std::filesystem::path;
using FluidJenda::InterfaceTransfer;
using Clock=std::chrono::steady_clock;
constexpr int LastTick=Bypass::Last+Bypass::Duration/Bypass::PerTick;

// The full experiment evolves the reservoir. The short experiment reuses
// the measured breach history, isolating feedback in the 4 m approach.
bool same(const Flow& a,const Flow& b,const Flow& whole)
{
    if (a.time!=whole.time || b.time!=whole.time || a.crossed!=whole.crossed ||
        a.lost!=0 || b.lost!=whole.lost) return false;
    for (int j=0;j<whole.ny;++j) for (int i=0;i<whole.nx;++i) {
        const auto w=whole.cells[j*whole.nx+i].water;
        const auto s=i<a.nx?a.cells[j*a.nx+i].water:b.cells[j*b.nx+i-a.nx].water;
        if (w.h!=s.h || w.qx!=s.qx || w.qy!=s.qy) return false;
    }
    return true;
}

struct Experiment {
    const std::string_view mode;
    const bool full,uniform,prescribed;
    const int origin,res,join;
    const Path dest;
    Lab::Valley scene{4};
    Flow& whole=scene.field;
    Flow a,b;
    Profiles profiles;
    Trips trips;
    Audit audit;
    Interval input;
    int sequence=0;
    double initial=0,forward=0,reverse=0;
    Clock::duration solverTime{};
    std::ifstream schedule,steps,faces;
    std::ofstream cuts,ticks,times,log;

    Experiment(const Path& root,std::string_view name):
        mode(name),full(mode=="mixed" || mode=="local" || mode=="control"),
        uniform(mode=="control" || mode=="cut-control"),prescribed(uniform || !full),
        origin(full?0:West),res(uniform?4:8),join(mode=="local"?Local:Shifted),
        dest(root/"coupled"/mode),a((join-origin)*4,Rows,.25),
        b((Lab::Valley::Width-join)*res,Height*res,1./res),profiles(res,join) {}

    bool open(const Path& root)
    {
        std::filesystem::create_directories(dest);
        if (!channel(b,res,join)) return false;
        a.roughness=whole.roughness;
        a.dry=whole.dry;
        if (full) a.section=whole.section;
        for (int j=0;j<Rows;++j) for (int i=0;i<a.nx;++i)
            a.cells[j*a.nx+i]=whole.cells[j*whole.nx+origin*4+i];
        initial=a.Volume();
        if (b.Volume()!=0 || initial!=(full?scene.initial:0.)) return false;
        std::string header;
        if (prescribed) {
            schedule.open(root/(full?"coupled/mixed/clock.csv":
                                uniform?"ghost/control/clock.csv":"ghost/fine/clock.csv"));
            if (!std::getline(schedule,header) || header!="interval,end_s") return false;
        }
        if (!full) {
            steps.open(root/"steps.csv");
            faces.open(root/"faces.csv");
            if (!std::getline(steps,header) || header!="step,end_s,dt_s,faces,net_m3,out_m3" ||
                !std::getline(faces,header) || header!="step,row,volume_m2_s,normal_m3_s2,tangent_m3_s2") return false;
        }
        cuts.open(dest/"profiles.csv");
        ticks.open(dest/"wave.csv");
        times.open(dest/"clock.csv");
        log.open(dest/"exchange.csv");
        cuts << std::setprecision(17)
             << "tick,x_m,axis_y_m,in_m3,out_m3,stored_m3,area_m2,lower_m,axis_m,upper_m\n";
        ticks << std::setprecision(17)
              << "tick,steps,retries,initial_m3,dam_m3,west_m3,in_m3,back_m3,stored_m3,lost_m3,depth_m\n";
        times << std::setprecision(17) << "interval,end_s\n";
        log << std::setprecision(17)
            << "step,end_s,dt_s,forward_m3,reverse_m3,west_x_m4_s,east_x_m4_s,y_m4_s,dam_m3\n";
        return cuts && ticks && times && log;
    }

    bool advance(int t)
    {
        const double end=t*.1;
        while (a.time<end) {
            if (!full && a.time==input.end) {
                if (!input.read(steps,faces,++sequence,a.time) || input.end>end) return false;
                input.impose(a);
            }
            double target=end;
            int interval=t;
            if (prescribed && (!row(schedule,interval,target) || interval<1 ||
                !(target>a.time && target<=end) || (full && interval!=t) ||
                (!full && target>input.end))) return false;
            do {
                if (!profiles.sample(b)) return false;
                InterfaceTransfer q;
                // Time only the breach and shared solver, excluding the profile
                // scan, car sampling, output and optional monolithic control.
                const auto before=Clock::now();
                if (full) Lab::ApplyBreach(a,a.time);
                if (!a.StepCoupled(b,target,q)) return false;
                solverTime+=Clock::now()-before;
                if (a.time!=b.time || a.steps!=b.steps ||
                    a.lastDt!=b.lastDt || !trips.observe(b,join) || !profiles.accept(b.lastDt)) return false;
                if (full && uniform) {
                    Lab::ApplyBreach(whole,whole.time);
                    if (!whole.Step(target) || whole.time!=a.time) return false;
                }
                if (!full) {
                    audit.accept(a);
                    if (a.time==input.end && !audit.check(input)) return false;
                }
                forward+=q.forward;
                reverse+=q.reverse;
                times << interval << ',' << a.time << '\n';
                log << a.steps << ',' << a.time << ',' << a.lastDt << ',' << q.forward << ','
                    << q.reverse << ',' << q.westNormal << ',' << q.eastNormal << ',' << q.tangent << ','
                    << (full?a.crossed:a.added-a.lost) << '\n';
            } while (a.time<target);
        }
        if (full && uniform && !same(a,b,whole)) return false;
        const double net=forward-reverse,up=a.Volume(),down=b.Volume(),supply=a.added-a.lost;
        if (b.added!=0 || (full && supply!=0) ||
            !(std::abs(up+net-initial-supply)<1e-7 && std::abs(down+b.lost-net)<1e-7 &&
              std::abs(up+down+b.lost-initial-supply)<1e-7) ||
            !profiles.snapshot(b,t,net,cuts)) return false;
        double depth=0;
        const int n=res/4;
        for (int j=0;j<n;++j) for (int i=0;i<n;++i)
            depth+=b.cells[(93*n+j)*b.nx+(101-join)*res+i].water.h/(n*n);
        ticks << t << ',' << a.steps << ',' << a.retries << ',' << initial << ','
              << (full?a.crossed:supply) << ',' << up << ',' << net << ',' << reverse << ','
              << down << ',' << b.lost << ',' << depth << '\n';
        if (t%50==0) {
            ticks.flush(); times.flush(); log.flush(); cuts.flush();
            std::cerr << mode << ' ' << a.time << " s, " << a.steps << " steps\n";
        }
        return true;
    }

    bool finish()
    {
        return (!prescribed || (schedule>>std::ws).eof()) &&
               (full || (input.end==a.time && (steps>>std::ws).eof() && (faces>>std::ws).eof())) &&
               cuts.flush() && ticks.flush() && times.flush() && log.flush() && trips.write(dest);
    }
};

bool run(const Path& root,std::string_view mode)
{
    Experiment one(root,mode);
    if (!one.open(root)) return false;
    for (int t=0;t<=LastTick;++t) if (!one.advance(t)) return false;
    return one.finish();
}

// Alternate the first solver each simulated second on a single thread.
// Each variant keeps its own CFL steps and hits every 0.1 s observation.
bool paired(const Path& root)
{
    Experiment base(root,"mixed"),local(root,"local");
    if (!base.open(root) || !local.open(root) || !base.advance(0) || !local.advance(0)) return false;
    std::ofstream timing(root/"coupled/timing.csv");
    timing << std::setprecision(17) << "end_s,order,mode,join_m,west_cells,east_cells,steps,solver_s\n";
    for (int t=0;t<LastTick;t+=10) {
        const bool flip=t/10%2;
        int order=0;
        for (auto* trial:{flip?&local:&base,flip?&base:&local}) {
            const auto steps=trial->a.steps;
            trial->solverTime={};
            for (int k=1;k<=10;++k) if (!trial->advance(t+k)) return false;
            const std::chrono::duration<double> elapsed=trial->solverTime;
            timing << t/10+1 << ',' << ++order << ',' << trial->mode << ',' << trial->join << ','
                   << trial->a.cells.size() << ',' << trial->b.cells.size() << ','
                   << trial->a.steps-steps << ',' << elapsed.count() << '\n';
        }
        if (!timing.flush()) return false;
    }
    return base.finish() && local.finish();
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const std::string_view mode=argv[1];
    if (mode=="paired") return paired(argv[2])?0:1;
    if (mode!="control" && mode!="mixed" && mode!="replay" && mode!="cut-control") return 2;
    return run(argv[2],mode)?0:1;
}
