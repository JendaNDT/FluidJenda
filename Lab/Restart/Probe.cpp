#include "../Gap/Block.h"
#include "../Hold/Layer.h"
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
             const Block& box,double gap,int tick,bool stopped) {
    const bool capture=tick<=8 || tick%4==0;
    Dwell::Layer layer;
    double squared=0;
    const double r=water.ContactRadius()-1.e-10;
    for (const auto& a:water.Particles()) {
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
            word(view,int(std::min(65535.,std::round(1.e5*std::sqrt(a.velocity.SquaredLength())))));
        }
    }
    const int below=layer.lower+layer.upper;
    if (!below || water.Particles().size()!=count) return false;
    const auto j=read(water);
    // Tick zero has no impulse yet. Never reuse the pre-intervention force.
    out<<tick<<','<<(stopped?"zero":"keep")<<','<<water.Time()<<','<<hz*j[0]<<','
       <<hz*j[1]<<','<<hz*j[2]<<','<<hz*j[3]<<','<<1.e6*water.Volume()<<','
       <<1000*std::sqrt(squared/count)<<','<<below;
    layer.write(out);
    out<<'\n';
    return out && view;
}

int run(const std::string& path,const std::string& output,int ticks) {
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
    ParticleLiquid keep,zero;
    if (!box.place(gap) || !keep.Reset(settings,samples)) return 4;
    for (auto& a:samples) a.velocity={};
    if (!zero.Reset(settings,std::move(samples))) return 4;
    const auto& original=keep.Particles();
    const auto& stopped=zero.Particles();
    for (int i=0;i<count;++i) {
        const auto a=original[i].position,b=stopped[i].position;
        if (a.x!=b.x || a.y!=b.y || a.z!=b.z || stopped[i].velocity.SquaredLength()!=0) return 4;
    }

    std::ofstream out(output),view(output+".bin",std::ios::binary);
    out<<std::setprecision(15)
       <<"tick,branch,time_s,water_N,density_N,bottom_N,bottom_density_N,total_ml,rms_mm_s,"
         "below_ml,layer_mm_s,vertical_mm_s,outward_mm_s,lower_ml,upper_ml,on_block_ml,on_floor_ml\n";
    for (int i=0;i<=ticks;++i) {
        if (i && (!keep.Step(1./hz,&box) || !zero.Step(1./hz,&box))) return 5;
        if (i==1) {
            const auto actual=read(keep);
            for (int k=0;k<4;++k)
                if (!(std::abs(actual[k]-reference[k])*hz<=1.e-7)) return 6;
        }
        if (!measure(out,view,keep,box,gap,i,false) ||
            !measure(out,view,zero,box,gap,i,true)) return 7;
        if (i%120==0 || i==1) {
            out.flush();
            std::cout<<output<<" tick "<<i<<" keep "<<hz*read(keep)[0]
                     <<" zero "<<hz*read(zero)[0]<<std::endl;
        }
    }
    out.close();view.close();
    return out && view?0:8;
}
}
int main(int argc,char** argv) {
    if (argc!=3 && argc!=4) return 2;
    return run(argv[1],argv[2],argc==4?std::stoi(argv[3]):hz);
}
