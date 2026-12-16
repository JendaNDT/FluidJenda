#include "FluidJenda/FloatingVessel.h"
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
bool run(const std::string& path,int mm,int hz,int grams,int tilt,bool scaled)
{
    if ((mm!=15 && mm!=10) || hz<240 || hz>1920 || grams<300 || grams>1000 ||
        tilt< -15 || tilt>15) return false;
    ParticleSettings s;
    s.spacing=.001*mm;
    s.mirrorWalls=true;
    if (scaled) s.smoothingHz=480;
    s.upper={.36,.27,.36};
    std::vector<LiquidParticle> samples;
    for (int k=0;k<120/mm;++k)
    for (int j=0;j<270/mm;++j)
    for (int i=0;i<360/mm;++i)
        samples.push_back({Point3{i+.5,j+.5,k+.5}*s.spacing,{}});
    ParticleLiquid liquid;
    FloatingVessel body;
    VesselGeometry g{.12,.075,.015,.015,grams*.001};
    if (!body.Start(g,{.18,.135,.18},tilt*rad) || !liquid.Reset(s,std::move(samples))) return false;
    const auto count=liquid.Particles().size();
    std::ofstream log(path),slice(path+".bin",std::ios::binary);
    log<<"time_s,centre_mm,velocity_m_s,angle_deg,omega_rad_s,force_N,torque_Nm,"
         "inside_ml,total_ml,min_bottom_mm,retries,error_Ns,error_Nms\n"<<std::setprecision(12);
    for (int i=0;i<=180;++i) {
        double vertical=0,moment=0,err=0,angular=0;
        int retries=0;
        while (i/60.-liquid.Time()>1.e-12) {
            double dt=std::min(i/60.-liquid.Time(),1./hz);
            const auto prior=body.Read();
            while (!body.Step(liquid,dt)) {
                dt*=.5;
                ++retries;
                if (dt<1.e-6) {
                    std::cerr<<"Rejected at "<<liquid.Time()<<" s, height "<<prior.centre.z
                             <<" angle "<<prior.angle/rad<<" speed "<<prior.velocity<<" spin "<<prior.speed<<'\n';
                    return false;
                }
            }
            const auto& r=body.Read();
            vertical+=liquid.BoundaryImpulse().z;
            moment+=liquid.BoundaryAngularImpulse(r.centre).y;
            err=std::max(err,std::abs(g.dryMass*(r.velocity-prior.velocity+9.81*dt)-r.waterForce*dt));
            angular=std::max(angular,std::abs(body.Inertia()*(r.speed-prior.speed)-r.waterTorque*dt));
            if (!(err<1.e-10 && angular<1.e-10 && std::isfinite(r.velocity+r.speed))) return false;
        }
        const auto& r=body.Read();
        const auto& wall=body.Boundary();
        const double bottom=std::min(wall.World({-.075,0,-.09}).z,wall.World({.075,0,-.09}).z);
        int inside=0;
        for (const auto& a:liquid.Particles()) {
            const auto p=a.position;
            if (wall.Contains(p)) ++inside;
            if (i%2==0 && std::abs(p.y-.135)<=.015001) {
                for (double x:{p.x,p.z}) {
                    const int u=static_cast<int>(std::lround(10000*x));
                    slice.put(static_cast<char>(u&255));slice.put(static_cast<char>(u>>8));
                }
                slice.put(static_cast<char>(std::lround((p.y-.12)*8000)));
            }
        }
        if (i%2==0) {slice.put(char(255));slice.put(char(255));}
        if (count!=liquid.Particles().size()) return false;
        log<<i/60.<<','<<1000*r.centre.z<<','<<r.velocity<<','<<r.angle/rad<<','<<r.speed
           <<','<<vertical*60<<','<<moment*60<<','<<inside*mm*mm*mm*.001<<','<<liquid.Volume()*1.e6
           <<','<<1000*bottom<<','<<retries<<','<<err<<','<<angular<<'\n';
        if (i%30==0) {
            log.flush();
            std::cout<<path<<" t "<<i/60.<<" z "<<r.centre.z<<" angle "<<r.angle/rad<<" load "<<vertical*60
                     <<" inside "<<inside<<" retries "<<retries<<std::endl;
        }
    }
    log.close();slice.close();
    return log && slice;
}
}
int main(int argc,char** argv)
{
    if (argc!=6 && !(argc==7 && std::string(argv[6])=="scaled")) return 2;
    return run(argv[1],std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4]),std::stoi(argv[5]),argc==7)?0:1;
}
