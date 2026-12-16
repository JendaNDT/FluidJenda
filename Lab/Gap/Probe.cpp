#include "Block.h"
#include "../Hold/Layer.h"
#include "../Range/Spacing.h"
#include <charconv>
#include <limits>
#include <iomanip>
#include <iostream>
#include <string>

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

int scan(const std::string& path,int radius,int frames,int holdStage=0,bool snapshot=false,int range=0,
         int layers=0,int freeFrames=120) {
    // Floor at z=0. Translate the solid and waterline together, filling
    // the space below with complete 10 mm layers of water.
    const double lift=layers*.01;
    const int arrival=holdStage*pitch+travel;
    const int release=holdStage?arrival+300:last;
    if ((radius!=48 && radius!=38) || frames<1 || frames>release+freeFrames) return 2;
    ParticleLiquid water;
    Block box;
    RangeLab::Spacing spacing;
    if (!tank(water,radius,range,layers)) return 3;
    std::ofstream out(path),view(path+".bin",std::ios::binary);
    out<<"frame,stage,gap_mm,velocity_mm_s,bottom_N,top_N,bottom_density_N,top_density_N,"
          "water_N,below_ml,central_ml,above_ml,far_ml,rms_mm_s,total_ml,retries";
    if (holdStage)
        out<<",layer_mm_s,vertical_mm_s,outward_mm_s,lower_ml,upper_ml,on_block_ml,on_floor_ml";
    if (range)
        out<<",range_mm,steps,min_mm,gap_min_mm,peak_pairs_8,peak_gap_pairs_8,peak_pairs_6,peak_pairs_1";
    out<<'\n'<<std::setprecision(12);
    double gap=target(0)+lift,v=0;
    for (int f=0;f<=frames;++f) {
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
                z=f>release?gap+v*dt:height((water.Time()+dt)*60,stage)+lift;
                if (z<.0096 || z>=.05+lift || !box.place(z)) return 4;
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
            if (f>release) v+=impulse/mass-9.81*dt;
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
        out<<f<<','<<stage<<','<<1000*gap<<','<<1000*v<<','<<60*up<<','<<60*(up-force)
           <<','<<60*upDensity<<','<<60*(upDensity-density)<<','<<60*force<<','<<below<<','
           <<central<<','<<above<<','<<far<<','<<1000*std::sqrt(rms/water.Particles().size())
           <<','<<water.Volume()*1.e6<<','<<retries;
        if (holdStage) {
            if (!below) return 8;
            layer.write(out);
            if (f>=arrival) Dwell::section(view,water);
        } else if (f%2==0) slice(view,water,water.Particles().size());
        if (range) out<<','<<range<<','<<steps<<','<<closest<<','<<under
                      <<','<<pairs8<<','<<under8<<','<<pairs6<<','<<pairs1;
        out<<'\n';
        if (f%pitch==0 || f==frames) {
            out.flush();
            std::cout<<path<<" frame "<<f<<" gap "<<gap*1000<<" force "<<60*force<<std::endl;
        }
    }
    out.close();view.close();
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
    if (trial=="depth" || trial=="initial" || trial=="sink") {
        if (argc!=6 && argc!=7) return 2;
        const std::string mode=argv[3],value=argv[5];
        const int stage=mode=="down"?4:mode=="up"?10:0;
        const auto number=[](const std::string& text,int& n) {
            const char* end=text.data()+text.size();
            const auto result=std::from_chars(text.data(),end,n);
            return result.ec==std::errc{} && result.ptr==end;
        };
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
