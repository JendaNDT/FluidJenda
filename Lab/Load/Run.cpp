#include "FluidJenda/VesselLoad.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace FluidJenda;
constexpr double rad=.017453292519943295;


// Median of uppermost centre heights in columns along each
// side. Add half a spacing to estimate the local free surface.
double level(std::vector<double>& heights,double spacing)
{
    std::sort(heights.begin(),heights.end());
    return (heights[(heights.size()-1)/2]+heights[heights.size()/2]+spacing)*.5;
}
void word(std::ostream& out,int v)
{
    out.put(char(v&255));out.put(char((v>>8)&255));
}
bool run(std::string path,int grams,int layers,int tilt,int height,int hz,int mm)
{
    if ((mm!=15 && mm!=10) || grams<400 || grams>2000 || layers<0 || layers>60/mm || tilt< -65 || tilt>65 ||
        height<180 || height>230 || (hz!=480 && hz!=960)) return false;
    const double spacing=mm*.001;
    const int columns=75/mm,rows=270/mm;
    const double ml=mm*mm*mm*.001;
    ParticleSettings s;
    s.spacing=spacing;s.mirrorWalls=true;s.upper={.36,.27,.36};
    s.smoothingHz=480;
    FloatingVessel body;
    VesselGeometry g{.12,.075,.015,.015,grams*.001};
    if (!body.Start(g,{.18,.135,height*.001},tilt*rad)) return false;
    const auto& cup=body.Boundary();
    if (std::min(cup.World({-.075,0,-.09}).z,cup.World({.075,0,-.09}).z)<.12) return false;
    std::vector<LiquidParticle> samples,fill;
    if (!VesselLoad::MakeFill(body,s,layers,288,1./480,fill)) return false;
    for (int k=0;k<120/mm;++k)
    for (int j=0;j<rows;++j)
    for (int i=0;i<360/mm;++i)
        samples.push_back({Point3{i+.5,j+.5,k+.5}*spacing,{}});
    samples.insert(samples.end(),fill.begin(),fill.end());
    ParticleLiquid liquid;
    VesselLoad load;
    if (!liquid.Reset(s,samples) || !load.Begin(body,liquid) ||
        std::abs(load.InitialVolume()*1.e6-layers*mm*14.4)>1.e-7) return false;
    std::ofstream log(path),slice(path+".bin",std::ios::binary);
    log<<"time_s,centre_mm,velocity_m_s,angle_deg,omega_rad_s,force_N,torque_Nm,"
         "inside_ml,retained_ml,above_ml,away_ml,entered_ml,total_ml,carried_g,"
         "water_x_mm,water_z_mm,combined_x_mm,combined_z_mm,base_mm,low_rim_mm,high_rim_mm,"
         "left_mm,right_mm,entries,exits,retries,support_N,support_Nm\n"<<std::setprecision(12);
    int in=0,out=0;
    for (int frame=0;frame<=120;++frame) {
        double vertical=0,moment=0,support=0,supportMoment=0;
        int retries=0;
        while (frame/60.-liquid.Time()>1.e-12) {
            double dt=std::min(frame/60.-liquid.Time(),1./hz);
            const auto prior=cup;
            while (!body.Step(liquid,dt,true)) {
                ++retries;dt*=.5;
                if (dt<1.e-6) {std::cerr<<path<<" step rejected at "<<liquid.Time()<<'\n';return false;}
            }
            support+=body.Read().supportForce*dt;
            supportMoment+=body.Read().supportTorque*dt;
            vertical+=liquid.BoundaryImpulse().z;
            moment+=liquid.BoundaryAngularImpulse(body.Read().centre).y;
            for (std::size_t i=0;i<samples.size();++i) {
                const auto p=liquid.Particles()[i].position;
                const bool now=cup.Contains(p),was=prior.Contains(samples[i].position);
                if (was!=now) {
                    const auto q=now?prior.Local(samples[i].position):cup.Local(p);
                    if (q.z< -1.e-10) {std::cerr<<path<<" side crossing "<<liquid.Time()<<'\n';return false;}
                    if (now) ++in;
                    else ++out;
                }
                samples[i].position=p;
            }
        }
        if (!load.Sample(body,liquid)) return false;
        const auto& r=body.Read();
        const auto& w=load.Read();
        if (std::abs(w.inside*1.e6-(int(fill.size())+in-out)*ml)>1.e-6) return false;
        std::vector<double> left(columns*rows),right(columns*rows);
        for (std::size_t i=0;i<samples.size();++i) {
            const auto p=samples[i].position;
            const double wall=std::min(p.x,.36-p.x);
            if (int(wall/spacing)<columns) {
                auto& strip=p.x<.18?left:right;
                auto& cell=strip[int(wall/spacing)*rows+int(p.y/spacing)];
                cell=std::max(cell,p.z);
            }
            if (frame%2==0 && std::abs(p.y-.135)<=.015001) {
                // Top two bits encode origin and instantaneous location.
                const int code=(load.WasInside(i)?2:0)+(cup.Contains(p)?1:0);
                word(slice,int(std::lround(10000*p.x))|(code<<13));
                word(slice,int(std::lround(10000*p.z)));
                slice.put(char(std::lround((p.y-.12)*8000)));
            }
        }
        if (frame%2==0) word(slice,65535);
        const double l=cup.World({-.075,0,0}).z,h=cup.World({.075,0,0}).z;
        const auto a=w.waterCentre,b=w.combinedCentre;
        log<<frame/60.<<','<<1000*r.centre.z<<','<<r.velocity<<','<<r.angle/rad<<','<<r.speed
           <<','<<vertical*60<<','<<moment*60<<','<<w.inside*1.e6<<','<<w.originalInside*1.e6
           <<','<<w.originalAbove*1.e6<<','<<w.originalAway*1.e6<<','<<w.fromOutside*1.e6
           <<','<<liquid.Volume()*1.e6<<','<<w.massKg*1000<<','<<1000*(a.x-.18)<<','<<1000*a.z
           <<','<<1000*(b.x-.18)<<','<<1000*b.z<<','<<1000*cup.World({0,0,-.09}).z
           <<','<<1000*std::min(l,h)<<','<<1000*std::max(l,h)<<','<<1000*level(left,spacing)<<','<<1000*level(right,spacing)
           <<','<<in<<','<<out<<','<<retries<<','<<support*60<<','<<supportMoment*60<<'\n';
        if (frame%60==0) {
            log.flush();
            std::cout<<path<<" t "<<frame/60<<" z "<<r.centre.z<<" pitch "<<r.angle/rad
                     <<" inside "<<w.inside*1.e6<<" from tank "<<w.fromOutside*1.e6<<std::endl;
        }
    }
    log.close();slice.close();
    return log && slice;
}
}
int main(int argc,char** argv)
{
    if (argc!=8) return 2;
    return run(argv[1],std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4]),
               std::stoi(argv[5]),std::stoi(argv[6]),std::stoi(argv[7]))?0:1;
}
