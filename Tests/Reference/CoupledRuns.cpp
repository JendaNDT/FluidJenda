#include "Profiles.h"
#include "WaveTrips.h"
#include <iostream>
#include <string_view>

namespace
{
using namespace Wave;
using Path=std::filesystem::path;
using FluidJenda::InterfaceTransfer;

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

bool run(const Path& root,std::string_view mode)
{
    const bool full=mode=="mixed" || mode=="control";
    const bool uniform=mode=="control" || mode=="cut-control";
    const int origin=full?0:West,res=uniform?4:8;
    const Path dest=root/"coupled"/mode;
    std::filesystem::create_directories(dest);
    Lab::Valley scene(4);
    Flow& whole=scene.field;
    Flow a((Shifted-origin)*4,Rows,.25);
    Flow b((Lab::Valley::Width-Shifted)*res,Height*res,1./res);
    if (!channel(b,res,Shifted)) return false;
    a.roughness=whole.roughness;
    a.dry=whole.dry;
    if (full) a.section=whole.section;
    for (int j=0;j<Rows;++j) for (int i=0;i<a.nx;++i)
        a.cells[j*a.nx+i]=whole.cells[j*whole.nx+origin*4+i];
    const double initial=a.Volume();
    if (b.Volume()!=0 || initial!=(full?scene.initial:0.)) return false;
    const bool prescribed=mode!="mixed";
    std::ifstream schedule,steps,faces;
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
    std::ofstream cuts(dest/"profiles.csv"),ticks(dest/"wave.csv"),times(dest/"clock.csv"),log(dest/"exchange.csv");
    cuts << std::setprecision(17)
         << "tick,x_m,axis_y_m,in_m3,out_m3,stored_m3,area_m2,lower_m,axis_m,upper_m\n";
    ticks << std::setprecision(17)
          << "tick,steps,retries,initial_m3,dam_m3,west_m3,in_m3,back_m3,stored_m3,lost_m3,depth_m\n";
    times << std::setprecision(17) << "interval,end_s\n";
    log << std::setprecision(17)
        << "step,end_s,dt_s,forward_m3,reverse_m3,west_x_m4_s,east_x_m4_s,y_m4_s,dam_m3\n";
    Profiles profiles(res,Shifted);
    Trips trips;
    Audit audit;
    Interval input;
    int sequence=0;
    double forward=0,reverse=0;
    for (int t=0;t<=Bypass::Last+Bypass::Duration/Bypass::PerTick;++t) {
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
                if (full) Lab::ApplyBreach(a,a.time);
                if (!profiles.sample(b)) return false;
                InterfaceTransfer q;
                if (!a.StepCoupled(b,target,q) || a.time!=b.time || a.steps!=b.steps ||
                    a.lastDt!=b.lastDt || !trips.observe(b,Shifted) || !profiles.accept(b.lastDt)) return false;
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
            depth+=b.cells[(93*n+j)*b.nx+(101-Shifted)*res+i].water.h/(n*n);
        ticks << t << ',' << a.steps << ',' << a.retries << ',' << initial << ','
              << (full?a.crossed:supply) << ',' << up << ',' << net << ',' << reverse << ','
              << down << ',' << b.lost << ',' << depth << '\n';
        if (t%50==0) {
            ticks.flush(); times.flush(); log.flush(); cuts.flush();
            std::cerr << mode << ' ' << a.time << " s, " << a.steps << " steps\n";
        }
    }
    return (!prescribed || (schedule>>std::ws).eof()) &&
           (full || (input.end==a.time && (steps>>std::ws).eof() && (faces>>std::ws).eof())) &&
           cuts.flush() && ticks.flush() && times.flush() && log.flush() && trips.write(dest);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const std::string_view mode=argv[1];
    if (mode!="control" && mode!="mixed" && mode!="replay" && mode!="cut-control") return 2;
    return run(argv[2],mode)?0:1;
}
