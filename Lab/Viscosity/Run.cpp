#include "../Particles/Pour.h"
#include "FluidJenda/OpenVessel.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace FluidJenda;
enum Scene { Drain, Ramp, Pouring, Stop };
constexpr const char* names[]={"drain","ramp","pour","stop"};
constexpr double outlet=.14, bore=.025, floorHeight=.08;
constexpr int hz=1200;

// The drain is a 20 mm thick plate with a cylindrical bore. Boundaries
// are resolved at particle radius, including the lip of the bore.
struct Rig final : ParticleBoundary {
    Scene scene;
    Pour::Jug jug;
    OpenVessel cup;
    explicit Rig(Scene mode):scene(mode) {}
    bool move(double time) {
        const double degrees=std::clamp((time-.1)*90.,0.,110.);
        const double omega=(degrees-jug.angle)*Pour::Rad*hz;
        jug=Pour::Jug(degrees);
        if (!cup.Set({},jug.World({-.05,0,0}),degrees*Pour::Rad)) return false;
        cup.SetMotion({0,0,Pour::Pivot},{},omega);
        return true;
    }
    // Signed distance to the annular plate in its radial cross section.
    static ViscousWall plate(Point3 p) {
        const double x=p.x-.05,y=p.y-.05,r=std::hypot(x,y);
        const double dr=bore-r,dz=std::abs(p.z-outlet+.01)-.01;
        const Point3 radial=r>0?Point3{-x/r,-y/r,0}:Point3{1,0,0};
        const Point3 vertical{0,0,p.z>outlet-.01?1.:-1.};
        if (dr>0 && dz>0) {
            const double length=std::hypot(dr,dz);
            return {(radial*dr+vertical*dz)*(1./length),{},length};
        }
        return dr>dz?ViscousWall{radial,{},dr}:ViscousWall{vertical,{},dz};
    }
    bool Project(Point3& p,double r) const override {
        if (scene==Pouring) return jug.Project(p,r);
        if (scene==Drain) {
            const auto face=plate(p);
            if (face.distance<r) p=p+face.normal*(r-face.distance);
        }
        return true;
    }
    ViscousWall ShearAt(Point3 p,double d) const override {
        if (scene==Ramp || scene==Stop) return {{0,0,1},{},p.z};
        if (scene==Drain) {
            auto face=plate(p);
            const double ax=std::min(p.x,.1-p.x),ay=std::min(p.y,.1-p.y);
            if (ax<face.distance) face={{1,0,0},{},ax};
            if (ay<face.distance) face={{0,1,0},{},ay};
            return face;
        }
        return cup.ShearAt(p,d);
    }
};

struct Result {
    double value=0,ms=0;
};
bool run(Scene scene,FluidMaterial f,bool enabled,std::ostream& out,std::ostream* points,Result& result,int scale=1,bool xyz=false)
{
    const double d=.01/scale,ml=1./(scale*scale*scale);
    const int count=400*scale*scale*scale;
    Rig rig(scene);
    ParticleSettings s;
    s.material=f;s.physicalViscosity=enabled;s.smoothing=0;s.spacing=d;
    s.upper={.1,.1,.25};
    Point3 start{},velocity{};
    if (scene==Drain) start.z=outlet;
    if (scene==Ramp) {
        s.upper={.85,.1,.15};
        s.gravity={9.81*std::sin(20*Pour::Rad),0,-9.81*std::cos(20*Pour::Rad)};
    }
    if (scene==Stop) {
        s.upper={.5,.1,.1};s.gravity={};velocity.x=.4;
    }
    if (scene==Pouring) {
        s.lower={-.18,-.075,0};s.upper={.24,.075,.44};
        start={-.1,-.05,Pour::Pivot-.13};
    }
    std::vector<LiquidParticle> particles;
    for (int z=0;z<4*scale;++z) for (int y=0;y<10*scale;++y) for (int x=0;x<10*scale;++x)
        particles.push_back({start+Point3{(x+.5)*d,(y+.5)*d,(z+.5)*d},velocity});
    ParticleLiquid a;
    if (!a.Reset(s,particles)) return false;
    const int rate=hz*scale;
    const int steps=scene==Pouring?2*rate:(scene==Ramp?rate*2/5:rate*4/5);
    using Clock=std::chrono::steady_clock;
    const double initial=.0004*f.DensityKgM3();
    for (int i=0;i<=steps;++i) {
        if (i) {
            if (scene==Pouring && !rig.move(double(i)/rate)) return false;
            const auto t=Clock::now();
            if (!a.Step(1./rate,&rig)) {
                std::cerr<<names[scene]<<" rejected step "<<i<<'\n';return false;
            }
            result.ms+=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
        }
        if (int(a.Particles().size())!=count || std::abs(a.MassKg()-initial)>1.e-12) return false;
        if (i%(rate/30)) continue;
        int source=0,received=0;
        double x=0,vx=0,energy=0;
        for (const auto& particle:a.Particles()) {
            const auto p=particle.position;
            if (scene==Drain) {source+=p.z>=outlet;received+=p.z<outlet-.02;}
            if (scene==Pouring) {source+=rig.jug.Contains(p);received+=p.z<floorHeight;}
            x+=p.x/count;vx+=particle.velocity.x/count;
            energy+=particle.velocity.SquaredLength()*initial/(2*count);
            if (points) {
                // The offline viewer uses XZ. Blender also needs the true depth.
                const double axes[]={p.x,p.y,p.z};
                for (int axis=0;axis<3;++axis) {
                    if (axis==1 && !xyz) continue;
                    const double u=axes[axis];
                    const auto n=static_cast<int>(std::lround(10000*u))+2000;
                    points->put(static_cast<char>(n&255));
                    points->put(static_cast<char>(n>>8));
                }
            }
        }
        if (scene==Ramp || scene==Stop) source=count;
        if (source+received>count || !std::isfinite(energy)) return false;
        result.value=scene==Ramp?x-.05:(scene==Stop?vx:received*ml);
        out<<names[scene]<<','<<f.Id()<<','<<enabled<<','<<double(i)/rate<<','<<rig.jug.angle<<','
           <<source*ml<<','<<(count-source-received)*ml<<','<<received*ml<<','<<x-.05<<','<<vx<<','
           <<energy<<','<<a.MassKg()<<'\n';
    }
    return true;
}
}

int main(int argc,char** argv)
{
    const bool fine=argc==3 && std::string(argv[2])=="fine";
    const bool xyz=argc==3 && std::string(argv[2])=="xyz";
    if (argc!=2 && !fine && !xyz) return 2;
    const std::string prefix=argv[1];
    std::ofstream out(prefix+".csv"),points(prefix+(xyz?".xyz.bin":".bin"),std::ios::binary);
    out<<"scene,id,viscosity,time_s,angle_deg,source_ml,transit_ml,received_ml,travel_m,vx_m_s,energy_J,mass_kg\n"<<std::setprecision(12);
    for (auto scene:{Drain,Ramp,Pouring,Stop}) {
        if (fine && scene!=Drain) continue;
        double end[3]{};
        for (const auto f:{FluidMaterial::Water(),FluidMaterial::Oil(),FluidMaterial::Honey()}) {
            for (const bool enabled:{false,true}) {
                if (fine && !enabled) continue;
                Result result;
                if (!run(scene,f,enabled,out,fine?nullptr:&points,result,fine?2:1,xyz)) return 1;
                if (enabled) end[f.Id()-1]=result.value;
                if (!enabled && scene==Stop && std::abs(result.value-.4)>1.e-7) return 3;
                std::cout<<names[scene]<<' '<<f.Id()<<' '<<enabled<<' '<<result.value<<' '<<result.ms<<std::endl;
            }
        }
        // Do not impose an ordering between oil and water at the orifice.
        if (!(end[0]>end[2] && end[1]>end[2] && end[2]>=0)) return 4;
        if ((scene==Ramp || scene==Stop) && end[0]<=end[1]) return 5;
    }
    out.close();points.close();
    return out && points?0:1;
}
