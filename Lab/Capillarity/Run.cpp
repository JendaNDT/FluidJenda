#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace FluidJenda;
constexpr double sigma=.072,pi=3.141592653589793;
constexpr double angles[]={40.,75.,115.};

struct Frame {
    double height=0,radius=0,width=0,rms=0;
    int neck=0,components=0;
};
// Connected at <=1.25 spacings. The initially separated drops have
// a 1.36 spacing gap, just inside the capillary support radius (1.8).
int components(const std::vector<LiquidParticle>& particles,double d)
{
    std::vector<bool> seen(particles.size());
    std::vector<std::size_t> stack;
    int groups=0;
    for (std::size_t root=0;root<particles.size();++root) {
        if (seen[root]) continue;
        seen[root]=true;
        ++groups;
        stack.push_back(root);
        while (!stack.empty()) {
            const auto p=particles[stack.back()].position;
            stack.pop_back();
            for (std::size_t j=0;j<particles.size();++j) {
                if (seen[j] || (p-particles[j].position).SquaredLength()>1.25*1.25*d*d) continue;
                seen[j]=true;
                stack.push_back(j);
            }
        }
    }
    return groups;
}
Frame measure(const ParticleLiquid& liquid)
{
    const double d=liquid.Spacing();
    Frame f;
    double m2=0;
    int layer=0;
    for (const auto& a:liquid.Particles()) {
        const auto p=a.position;
        f.height=std::max(f.height,p.z+.48*d);
        f.width=std::max(f.width,std::abs(p.x)+.48*d);
        if (p.z<d) {m2+=p.x*p.x+p.y*p.y;++layer;}
        if (std::abs(p.x)<.5*d) ++f.neck;
        f.rms+=a.velocity.SquaredLength();
    }
    // A circular uniform footprint has <r^2> = a^2/2.
    if (layer) f.radius=std::sqrt(2*m2/layer);
    f.rms=std::sqrt(f.rms/liquid.Particles().size());
    f.components=components(liquid.Particles(),d);
    return f;
}
bool run(int scene,bool enabled,int refinement,std::ostream& out,std::ostream& points,Frame& final)
{
    const bool merge=scene==3;
    const int steps=refinement?4000:2000;
    const double dt=.038/steps;
    // The two hemispherical seeds have 276 and 1088 sites. Fix their volume.
    const double d=.000125*(refinement==2?std::cbrt(276./1088):1.);
    ParticleSettings s;
    s.spacing=d;s.lower={-20*d,-20*d,0};s.upper={20*d,20*d,24*d};s.gravity={};
    s.mirrorWalls=true;s.smoothing=.6;s.iterations=3;
    s.capillarity={enabled?sigma:0.,!merge,merge?90.:angles[scene]};
    std::vector<LiquidParticle> cloud;
    const int radius=merge?3:(refinement==2?8:5);
    for (int x=-radius;x<radius;++x)
    for (int y=-radius;y<radius;++y)
    for (int z=merge?-radius:0;z<radius;++z) {
        const Point3 p{x+.5,y+.5,z+.5};
        if (p.SquaredLength()>=radius*radius) continue;
        if (merge) {
            for (double offset:{-3.18,3.18}) cloud.push_back({(p+Point3{offset,0,10})*d,{}});
        } else cloud.push_back({p*d,{}});
    }
    ParticleLiquid a;
    if (!a.Reset(s,cloud)) return false;
    const auto volume=a.Volume();
    if (!merge && std::abs(volume*1.e9-.5390625)>1.e-10) return false;
    SphericalCap ref;
    if (!merge && !EquilibriumCap(volume,{sigma,true,angles[scene]},ref)) return false;
    for (int tick=0;tick<=steps;++tick) {
        if (tick && !a.Step(dt)) {std::cerr<<"rejected "<<scene<<' '<<tick<<'\n';return false;}
        if (a.Volume()!=volume || a.Particles().size()!=cloud.size()) return false;
        if (tick%(steps/80)) continue;
        final=measure(a);
        if (merge && (tick==0 || !enabled) && final.components!=2) return false;
        if (merge && enabled && tick>=steps-250 && final.components!=1) return false;
        Point3 centre;
        for (const auto& sample:a.Particles()) {
            centre=centre+sample.position;
            for (double v:{sample.position.x,sample.position.y,sample.position.z}) {
                const int code=static_cast<int>(std::lround(10000*v/d))+250000;
                if (code<0 || code>=1<<24) return false;
                for (int shift:{0,8,16}) points.put(static_cast<char>((code>>shift)&255));
            }
        }
        centre=centre*(1./cloud.size());
        if (merge && (centre-Point3{0,0,10*d}).SquaredLength()>1.e-20) return false;
        out<<scene<<','<<enabled<<','<<tick*dt*1000<<','<<a.Particles().size()<<','
           <<a.Volume()*1.e9<<','<<a.MassKg()*1.e6<<','<<s.capillarity.tensionNm<<','
           <<(merge?0:angles[scene])<<','<<ref.baseRadius*1000<<','<<ref.height*1000<<','
           <<ref.pressurePa<<','<<final.radius*1000<<','<<(merge?0:final.height*1000)<<','
           <<(merge?0:2*std::atan2(final.height,final.radius)*180/pi)<<','<<final.neck<<','
           <<final.width*2000<<','<<final.rms<<','<<final.components<<'\n';
    }
    return true;
}
}
int main(int argc,char** argv)
{
    if (argc<2 || argc>3) return 2;
    const std::string option=argc==3?argv[2]:"";
    const int refinement=option=="fine"?2:(option=="half"?1:0);
    if (argc==3 && !refinement) return 2;
    const std::string prefix=argv[1];
    std::ofstream out(prefix+".csv"),points(prefix+".bin",std::ios::binary);
    out<<"scene,on,time_ms,count,volume_uL,mass_mg,sigma_N_m,target_deg,ideal_radius_mm,"
         "ideal_height_mm,ideal_pressure_Pa,radius_mm,height_mm,apparent_deg,neck,width_mm,rms_m_s,components\n"
       <<std::setprecision(12);
    Frame results[4][2];
    for (int scene=0;scene<=3;++scene) for (int mode=0;mode<=1;++mode) {
        if (refinement && (scene==3 || !mode)) continue;
        auto& f=results[scene][mode];
        if (!run(scene,mode,refinement,out,points,f)) return 1;
        std::cout<<scene<<' '<<mode<<" radius "<<f.radius*1000<<" height "<<f.height*1000
                 <<" groups "<<f.components
                 <<" neck "<<f.neck<<" width "<<f.width*2000<<std::endl;
    }
    out.close();points.close();
    if (!out || !points) return 3;
    if (refinement) return 0;
    if (!(results[0][1].radius>results[1][1].radius && results[1][1].radius>results[2][1].radius &&
          results[0][1].height<results[1][1].height && results[1][1].height<results[2][1].height)) return 4;
    return results[3][0].neck==0 && results[3][1].neck>10 && results[3][1].width<results[3][0].width?0:5;
}
