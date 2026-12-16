#include "../Gap/Block.h"
#include "../Hold/Layer.h"
#include "../Range/Spacing.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace Basin;
constexpr int count=10449, hz=480;
using Impulses=std::array<double,4>;
Impulses read(const ParticleLiquid& water) {
    return {water.BoundaryImpulse().z,water.BoundaryDensityImpulse().z,
            water.UpwardImpulse(),water.UpwardDensityImpulse()};
}

bool measure(std::ostream& out,std::ostream& view,const ParticleLiquid& water,
             const Block& box,double gap,int tick,const char* branch,RangeLab::Spacing* spacing) {
    if (spacing && !spacing->measure(water.Particles(),gap)) return false;
    const bool capture=tick<=8 || tick%4==0;
    Dwell::Layer layer;
    double squared=0;
    const double r=water.ContactRadius()-1.e-10;
    for (std::size_t i=0;i<water.Particles().size();++i) {
        const auto& a=water.Particles()[i];
        const auto p=a.position;
        const double x=std::abs(p.x-.165),y=std::abs(p.y-.135);
        const Point3 delta{std::max(0.,x-.075),std::max(0.,y-.075),
                           std::max(0.,std::abs(p.z-box.mid)-.045)};
        if (!(delta.SquaredLength()>=r*r)) return false;
        squared+=a.velocity.SquaredLength();
        if (x>=.075 || y>=.075 || p.z>=gap) continue;
        layer.add(a,gap,water.ContactRadius());
        if (capture) {
            // Plan view. Positions in 0.1 mm, speed in 0.01 mm/s (saturated).
            word(view,int(std::lround(10000*(p.x-.09))));
            word(view,int(std::lround(10000*(p.y-.06))));
            view.put(char(std::lround(10000*p.z)));
            // In range trials encode the nearest distance in 0.001 mm instead.
            if (spacing) word(view,int(std::lround(1.e6*std::sqrt(spacing->nearest2[i]))));
            else word(view,int(std::min(65535.,std::round(1.e5*std::sqrt(a.velocity.SquaredLength())))));
        }
    }
    const int below=layer.lower+layer.upper;
    if (!below || water.Particles().size()!=count) return false;
    const auto j=read(water);
    // Tick zero has no impulse yet. Never reuse the pre-intervention force.
    out<<tick<<','<<branch<<','<<water.Time()<<','<<hz*j[0]<<','
       <<hz*j[1]<<','<<hz*j[2]<<','<<hz*j[3]<<','<<1.e6*water.Volume()<<','
       <<1000*std::sqrt(squared/count)<<','<<below;
    layer.write(out);
    if (spacing) spacing->write(out);
    out<<'\n';
    return out && view;
}

int run(const std::string& path,const std::string& output,int ticks,bool range) {
    if (ticks<1 || ticks>hz) return 2;
    std::ifstream in(path);
    int radius,stage;
    double gap,time;
    if (!(in>>radius>>stage>>gap>>time) || (radius!=38 && radius!=48) ||
        (stage!=4 && stage!=10) || !(std::abs(gap-.0175)<1.e-12) ||
        !(std::abs(time-(stage*36+9+300)/60.)<1.e-9)) return 3;
    std::vector<LiquidParticle> samples(count);
    for (auto& a:samples) {
        auto& p=a.position;
        auto& v=a.velocity;
        if (!(in>>p.x>>p.y>>p.z>>v.x>>v.y>>v.z)) return 3;
    }
    Impulses reference;
    for (auto& value:reference) if (!(in>>value)) return 3;
    std::string extra;
    if (in>>extra) return 3;

    const auto settings=blockSettings(radius);
    Block box;
    ParticleLiquid baseline,variant;
    if (range) for (auto& a:samples) a.velocity={};
    if (!box.place(gap) || !baseline.Reset(settings,samples)) return 4;
    for (auto& a:samples) a.velocity={};
    if (!variant.Reset(settings,std::move(samples))) return 4;
    RangeLab::Spacing diagnostics;
    if (range) {
        auto rule=settings.separation;
        rule.distance=.8;
        if (!variant.SetSeparation(rule)) return 4;
    }
    const auto& original=baseline.Particles();
    const auto& stopped=variant.Particles();
    for (int i=0;i<count;++i) {
        const auto a=original[i].position,b=stopped[i].position;
        if (a.x!=b.x || a.y!=b.y || a.z!=b.z || stopped[i].velocity.SquaredLength()!=0) return 4;
    }

    std::ofstream out(output),view(output+".bin",std::ios::binary);
    out<<std::setprecision(15)
       <<"tick,branch,time_s,water_N,density_N,bottom_N,bottom_density_N,total_ml,rms_mm_s,"
         "below_ml,layer_mm_s,vertical_mm_s,outward_mm_s,lower_ml,upper_ml,on_block_ml,on_floor_ml";
    if (range) out<<",min_mm,gap_min_mm,pairs_8,gap_pairs_8,pairs_6,pairs_1";
    out<<'\n';
    for (int i=0;i<=ticks;++i) {
        if (i && (!baseline.Step(1./hz,&box) || !variant.Step(1./hz,&box))) return 5;
        if (i==1 && !range) {
            const auto actual=read(baseline);
            for (int k=0;k<4;++k)
                if (!(std::abs(actual[k]-reference[k])*hz<=1.e-7)) return 6;
        }
        if (!measure(out,view,baseline,box,gap,i,range?"9":"keep",range?&diagnostics:nullptr) ||
            !measure(out,view,variant,box,gap,i,range?"8":"zero",range?&diagnostics:nullptr)) return 7;
        if (i%120==0 || i==1) {
            out.flush();
            std::cout<<output<<" tick "<<i<<(range?" 9 mm ":" keep ")<<hz*read(baseline)[0]
                     <<(range?" 8 mm ":" zero ")<<hz*read(variant)[0]<<std::endl;
        }
    }
    out.close();view.close();
    return out && view?0:8;
}
}
int main(int argc,char** argv) {
    const bool range=argc>=4 && std::string(argv[3])=="range";
    const int n=range?4:3;
    if (argc!=n && argc!=n+1) return 2;
    return run(argv[1],argv[2],argc==n+1?std::stoi(argv[n]):hz,range);
}
