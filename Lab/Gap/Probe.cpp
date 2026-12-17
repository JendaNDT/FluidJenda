#include "Block.h"
#include "../Return/Excursion.h"
#include "../Hold/Layer.h"
#include "../Range/Spacing.h"
#include <charconv>
#include <limits>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>

namespace {
using namespace Basin;
constexpr int pitch=36, travel=9, last=14*pitch;

double target(int stage) {
    return stage==0?.02:.01+.0025*std::abs(stage-7);
}
double height(double frame,int stage) {
    if (!stage) return target(0);
    const double t=std::clamp((frame-stage*pitch)/travel,0.,1.);
    return target(stage-1)+(target(stage)-target(stage-1))*t*t*(3-2*t);
}
bool tank(ParticleLiquid& water,int radius,int range,int layers) {
    auto s=blockSettings(radius);
    if (range) s.separation.distance=range/10.;
    std::vector<LiquidParticle> samples;
    for (int k=0;k<14+layers;++k)
    for (int j=0;j<27;++j)
    for (int i=0;i<33;++i) {
        if (k>=2+layers && k<11+layers && i>=9 && i<24 && j>=6 && j<21) continue;
        samples.push_back({Point3{i+.5,j+.5,k+.5}*.01,{}});
    }
    return water.Reset(s,std::move(samples));
}

// Only the liquid, block position and frame are needed to resume a held
// block at rest. The liquid owns its clock and all its particle buffers.
struct ReleaseState {
    ParticleLiquid water;
    double gap=0;
    int frame=0;
};

int scan(const std::string& path,int radius,int frames,int holdStage=0,bool snapshot=false,int range=0,
         int layers=0,int freeFrames=120,ReleaseState* held=nullptr,int grams=0,
         const ReturnLab::Excursion* excursion=nullptr,int extraHold=0,int supportPercent=50) {
    // Floor at z=0. Translate the solid and waterline together, filling
    // the space below with complete 10 mm layers of water.
    const double lift=layers*.01;
    const int arrival=holdStage*pitch+travel;
    if (grams && (!held || grams<0)) return 2;
    const int start=grams?held->frame:0;
    const int release=grams?start+(excursion?excursion->releaseDelay():0):(holdStage?arrival+300+extraHold:last);
    if ((radius!=48 && radius!=38) || frames<1 || frames>release+freeFrames) return 2;
    ParticleLiquid water;
    Block box;
    box.supportPercent=supportPercent;
    RangeLab::Spacing spacing;
    // A mass trial copies the complete state at release, including the clock.
    // The block has zero velocity at this instant in all three branches.
    if (grams) water=held->water;
    else if (!tank(water,radius,range,layers)) return 3;
    const double massKg=grams?grams/1000.:mass;
    std::ofstream out(path),view(path+".bin",std::ios::binary);
    out<<"frame,stage,gap_mm,velocity_mm_s,bottom_N,top_N,bottom_density_N,top_density_N,"
          "water_N,below_ml,central_ml,above_ml,far_ml,rms_mm_s,total_ml,retries";
    if (holdStage)
        out<<",layer_mm_s,vertical_mm_s,outward_mm_s,lower_ml,upper_ml,on_block_ml,on_floor_ml";
    if (range)
        out<<",range_mm,steps,min_mm,gap_min_mm,peak_pairs_8,peak_gap_pairs_8,peak_pairs_6,peak_pairs_1";
    out<<'\n'<<std::setprecision(12);
    double gap=grams?held->gap:target(0)+lift,v=0;
    std::ofstream impulses;
    if (grams) {
        impulses.open(path+".steps");
        impulses<<"step,dt_s,gap_mm,bottom_Ns,top_Ns,water_Ns,velocity_mm_s\n"
                <<std::setprecision(std::numeric_limits<double>::max_digits10);
    }
    for (int f=grams?start+1:0;f<=frames;++f) {
        const int stage=holdStage && f>=arrival?holdStage:(f?(f-1)/pitch:0);
        double force=0,up=0,density=0,upDensity=0;
        int retries=0,steps=0;
        // The initial lattice is exactly 10 mm. Subsequent extrema cover
        // every accepted substep of this frame, including any subdivisions.
        double closest=10,under=10;
        int pairs8=0,under8=0,pairs6=0,pairs1=0;
        while (f/60.-water.Time()>1.e-12) {
            double dt=std::min(1./480,f/60.-water.Time()),z;
            for (;;) {
                if (f>release) z=gap+v*dt;
                else if (excursion) z=held->gap+excursion->position((water.Time()+dt)*60-start);
                else z=height((water.Time()+dt)*60,stage)+lift;
                if (z<.0096 || z>=.05+lift || !box.place(z,massKg)) return 4;
                if (std::abs(z-gap)<=water.ContactRadius() && water.Step(dt,&box)) break;
                if ((dt*=.5)<1.e-6) return 5;
                ++retries;
            }
            gap=z;
            if (range) {
                if (!spacing.measure(water.Particles(),gap)) return 11;
                ++steps;
                closest=std::min(closest,spacing.minimum);
                under=std::min(under,spacing.under);
                pairs8=std::max(pairs8,spacing.pairs8);
                under8=std::max(under8,spacing.under8);
                pairs6=std::max(pairs6,spacing.pairs6);
                pairs1=std::max(pairs1,spacing.pairs1);
            }
            const double impulse=water.BoundaryImpulse().z;
            if (f>release) v+=impulse/massKg-9.81*dt;
            if (grams && f==release+1)
                impulses<<steps<<','<<dt<<','<<1000*gap<<','<<water.UpwardImpulse()<<','
                        <<water.UpwardImpulse()-impulse<<','<<impulse<<','<<1000*v<<'\n';
            force+=impulse;
            up+=water.UpwardImpulse();
            density+=water.BoundaryDensityImpulse().z;
            upDensity+=water.UpwardDensityImpulse();
            // Independent distance to the closed solid, after every substep.
            for (const auto& a:water.Particles()) {
                const auto p=a.position;
                const Point3 delta{std::max(0.,std::abs(p.x-.165)-.075),
                                   std::max(0.,std::abs(p.y-.135)-.075),
                                   std::max(0.,std::abs(p.z-box.mid)-.045)};
                const double r=water.ContactRadius()-1.e-10;
                if (!(delta.SquaredLength()>=r*r)) return 6;
            }
        }
        int below=0,central=0,above=0,far=0;
        double rms=0;
        Dwell::Layer layer;
        for (const auto& a:water.Particles()) {
            const auto p=a.position;
            const double r=std::max(std::abs(p.x-.165),std::abs(p.y-.135));
            if (r<.075 && p.z<gap) {
                ++below;
                if (r<.05) ++central;
                if (holdStage) layer.add(a,gap,water.ContactRadius());
            }
            if (r<.075 && p.z>gap+.09) ++above;
            if (r>.105) ++far;
            rms+=a.velocity.SquaredLength();
        }
        const double speed=excursion && f<=release?excursion->velocity(f-start):v;
        out<<f<<','<<stage<<','<<1000*gap<<','<<1000*speed<<','<<60*up<<','<<60*(up-force)
           <<','<<60*upDensity<<','<<60*(upDensity-density)<<','<<60*force<<','<<below<<','
           <<central<<','<<above<<','<<far<<','<<1000*std::sqrt(rms/water.Particles().size())
           <<','<<water.Volume()*1.e6<<','<<retries;
        if (holdStage) {
            if (!below) return 8;
            layer.write(out);
            if (f>=arrival || excursion) Dwell::section(view,water);
        } else if (f%2==0) slice(view,water,water.Particles().size());
        if (range) out<<','<<range<<','<<steps<<','<<closest<<','<<under
                      <<','<<pairs8<<','<<under8<<','<<pairs6<<','<<pairs1;
        out<<'\n';
        if (f%pitch==0 || f==frames || (excursion && (f==start+excursion->leg || f==start+2*excursion->leg || f==release || f==release+1))) {
            out.flush();
            std::cout<<path<<" frame "<<f<<" gap "<<gap*1000<<" force "<<60*force<<std::endl;
        }
    }
    out.close();view.close();
    if (grams) {
        impulses.close();
        if (!impulses) return 12;
    } else if (held) *held={std::move(water),gap,frames};
    if (snapshot) {
        // Lossless decimal checkpoint and one uninterrupted reference step
        // with the block still held. Neither changes the original v36 trace.
        std::ofstream state(path+".state");
        state<<std::setprecision(std::numeric_limits<double>::max_digits10)
             <<radius<<' '<<holdStage<<' '<<gap<<' '<<water.Time()<<'\n';
        for (const auto& a:water.Particles())
            state<<a.position.x<<' '<<a.position.y<<' '<<a.position.z<<' '
                 <<a.velocity.x<<' '<<a.velocity.y<<' '<<a.velocity.z<<'\n';
        if (!water.Step(1./480,&box)) return 9;
        state<<water.BoundaryImpulse().z<<' '<<water.BoundaryDensityImpulse().z
             <<' '<<water.UpwardImpulse()<<' '<<water.UpwardDensityImpulse()<<'\n';
        state.close();
        if (!state) return 10;
    }
    return out && view?0:7;
}
}
int main(int argc,char** argv) {
    const std::string trial=argc>=5?argv[4]:"";
    if (trial=="depth" || trial=="initial" || trial=="sink" ||
        trial=="mass" || trial=="return" || trial=="velocity" || trial=="gravity" || trial=="prepared") {
        if (argc!=6 && argc!=7) return 2;
        const std::string mode=argv[3],value=argv[5];
        const int stage=mode=="down"?4:mode=="up"?10:0;
        const auto number=[](const std::string& text,int& n) {
            const char* end=text.data()+text.size();
            const auto result=std::from_chars(text.data(),end,n);
            return result.ec==std::errc{} && result.ptr==end;
        };
        if (trial=="velocity" || trial=="gravity" || trial=="prepared") {
            int radius=0;
            const bool quick=mode=="lattice";
            int support=50;
            if (trial=="prepared" && (argc!=7 || !number(argv[6],support) ||
                (support!=40 && support!=50 && support!=60))) return 2;
            if (argc!=(trial=="prepared"?7:6) || value!="30" || (!quick && !stage) ||
                !number(argv[2],radius) || (radius!=38 && radius!=48)) return 2;
            const std::string base=argv[1];
            // Match the still branch of v43/v44, including its second hold.
            const int extra=ReturnLab::Excursion{0}.releaseDelay();
            const int start=quick?1:stage*pitch+travel+300+extra;
            const int marker=quick?4:stage;
            // v46 takes the existing lossless checkpoint at the v45 release.
            // Its reference step keeps the block fixed and the velocities intact.
            if (trial=="gravity" || trial=="prepared")
                return scan(base+".csv",radius,start,marker,true,9,3,600,nullptr,0,nullptr,extra,support);
            ReleaseState original;
            const int result=scan(base+".csv",radius,start,marker,false,9,3,600,
                                  &original,0,nullptr,extra);
            if (result) return result;
            auto stopped=original;
            stopped.water.ZeroVelocities();
            if (stopped.water.Time()!=original.water.Time() ||
                stopped.water.Volume()!=original.water.Volume()) return 13;
            const auto& a=original.water.Particles();
            const auto& b=stopped.water.Particles();
            double speed2=0,peak2=0;
            Point3 total{};
            for (std::size_t i=0;i<a.size();++i) {
                const auto x=a[i].position,y=b[i].position;
                if (x.x!=y.x || x.y!=y.y || x.z!=y.z || b[i].velocity.SquaredLength()!=0)
                    return 13;
                const double v2=a[i].velocity.SquaredLength();
                speed2+=v2;
                peak2=std::max(peak2,v2);
                total=total+a[i].velocity;
            }
            if (!(speed2>0)) return 13;
            std::ofstream initial(base+".initial");
            initial<<"frame,time_s,count,gap_mm,rms_mm_s,peak_mm_s,px_Ns,py_Ns,pz_Ns,energy_J,residual_mm_s\n"
                   <<std::setprecision(std::numeric_limits<double>::max_digits10)
                   <<start<<','<<original.water.Time()<<','<<a.size()<<','<<1000*original.gap
                   <<','<<1000*std::sqrt(speed2/a.size())<<','<<1000*std::sqrt(peak2)
                   <<','<<total.x*.001<<','<<total.y*.001<<','<<total.z*.001
                   <<','<<speed2*.0005<<",0\n";
            initial.close();
            if (!initial) return 7;
            // Replay the archived control for one frame before using its full trace.
            const int check=scan(base+"-check.csv",radius,start+1,marker,false,9,3,600,&original,2025);
            if (check) return check;
            return scan(base+"-zero.csv",radius,start+(quick?2:600),marker,false,9,3,600,&stopped,2025);
        }
        if (trial=="return") {
            int radius=0;
            const bool quick=mode=="lattice";
            if (argc!=6 || value!="30" || (!quick && !stage) ||
                !number(argv[2],radius) || (radius!=38 && radius!=48)) return 2;
            ReleaseState held;
            const std::string base=argv[1];
            if (quick) {
                if (!tank(held.water,radius,9,3)) return 3;
                held.gap=target(0)+.03;
            } else {
                const int start=stage*pitch+travel+300;
                const int result=scan(base+".csv",radius,start,stage,false,9,3,600,&held);
                if (result) return result;
                // Replay one neutral frame from the common state for the v42 check.
                const int check=scan(base+"-check.csv",radius,start+1,stage,false,9,3,600,&held,2025);
                if (check) return check;
            }
            for (int sign:{0,1,-1}) {
                ReturnLab::Excursion motion{sign};
                if (quick) { motion.leg=2; motion.wait=1; }
                const int stop=held.frame+motion.releaseDelay()+(quick?1:600);
                const std::string name=sign==0?"still":sign>0?"rise":"dip";
                const int result=scan(base+"-"+name+".csv",radius,stop,quick?4:stage,false,9,3,600,
                                      &held,2025,&motion);
                if (result) return result;
            }
            return 0;
        }
        if (trial=="mass") {
            int radius=0,n=600;
            if (value!="30" || !number(argv[2],radius) || (radius!=38 && radius!=48) ||
                (argc==7 && !number(argv[6],n)) || n<1 || n>600) return 2;
            ReleaseState held;
            const std::string base=argv[1];
            if (stage) {
                const int release=stage*pitch+travel+300;
                const int result=scan(base+".csv",radius,release,stage,false,9,3,600,&held);
                if (result) return result;
            } else {
                // Short integration test from the initial lattice only.
                if (mode!="lattice" || n!=1) return 2;
                if (!tank(held.water,radius,9,3)) return 3;
                held.gap=target(0)+.03;
            }
            // v41 supplies the remaining frames for the 2356 g control.
            for (int grams:{2356,1694,2025}) {
                const int stop=held.frame+(grams==2356?1:n);
                const int result=scan(base+"-"+std::to_string(grams)+".csv",radius,stop,
                            stage,false,9,3,600,&held,grams);
                if (result) return result;
            }
            return 0;
        }
        const int freeFrames=trial=="sink"?600:120;
        int radius=0,frames=stage*pitch+travel+300+freeFrames;
        if (!stage || !number(argv[2],radius) || (argc==7 && !number(argv[6],frames))) return 2;
        if (trial=="sink") {
            if (value!="30") return 2;
            return scan(argv[1],radius,frames,stage,false,9,3,freeFrames);
        }
        if (trial=="depth") {
            if (value!="0" && value!="30") return 2;
            return scan(argv[1],radius,frames,stage,false,9,value=="30"?3:0);
        }
        if (value!="8" && value!="9") return 2;
        return scan(argv[1],radius,frames,stage,false,value=="8"?8:9);
    }
    if (argc==4 || argc==5) {
        const std::string mode=argv[3];
        const int stage=mode=="down"?4:mode=="up"?10:0;
        if (stage && argc==5 && std::string(argv[4])=="snapshot")
            return scan(argv[1],std::stoi(argv[2]),stage*pitch+travel+300,stage,true);
        if (stage) return scan(argv[1],std::stoi(argv[2]),
            argc==5?std::stoi(argv[4]):stage*pitch+travel+420,stage);
        if (argc==5) return 2;
    }
    if (argc!=3 && argc!=4) return 2;
    return scan(argv[1],std::stoi(argv[2]),argc==4?std::stoi(argv[3]):last+120);
}
