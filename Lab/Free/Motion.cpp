#include "Tank.h"
#include "FluidJenda/FreeVessel.h"
#include <iomanip>
#include <iostream>
#include <string>

using namespace Basin;
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const std::string file=argv[1],mode=argv[2];
    const bool dry=mode=="dry",heavy=mode=="deck",loaded=mode=="load";
    if (!dry && !loaded && !heavy && mode!="swim") return 2;
    ParticleLiquid water;
    ParticleSettings s;
    s.upper={.33,.27,.36};s.spacing=.015;
    if (!loaded && !(dry?water.Prepare(s):bath(water,15,false))) return 3;
    FreeVessel body;
    VesselGeometry g{.12,.075,.015,.015,heavy?2.2:.75};
    if (loaded) {
        const Point3 v{.015,-.01,-.03};
        if (!body.Start(g,{.16,.134,.082},VesselRotation::Vector({.05,-.06,.14}),v)) return 4;
        std::vector<LiquidParticle> samples;
        for (int i=0;i<8;++i) for (int j=0;j<8;++j) for (int k=0;k<2;++k)
            samples.push_back({body.World({(i-3.5)*.015,(j-3.5)*.015,(k+.5)*.015-.075}),v});
        s.mirrorWalls=true;s.smoothingHz=480;
        if (!water.Reset(s,std::move(samples))) return 3;
    } else if (!body.Start(g,{.16,.134,.185},VesselRotation::Vector({.11,-.13,.14}),
                    {.045,-.024,-.03},{.4,-.23,.7},heavy?.065:0)) return 4;
    std::vector<bool> reachedRim(water.Particles().size(),false);
    std::ofstream out(file),view(file+".bin",std::ios::binary);
    out<<"time_s,x_mm,y_mm,z_mm,vx,vy,vz,wx,wy,wz,qw,qx,qy,qz,min_z_mm,water_x_N,water_y_N,water_z_N,contact_x_N,contact_y_N,contact_z_N,inside_ml,particles,retries\n"<<std::setprecision(12);
    for (int frame=0;frame<=120;++frame) {
        Point3 waterJ,contactJ;
        int retries=0;
        while (frame/60.-water.Time()>1.e-12) {
            double dt=std::min(1./480,frame/60.-water.Time());
            while (!body.Step(water,dt)) {
                if ((dt*=.5)<1.e-6) {std::cerr<<mode<<" stop "<<water.Time()<<std::endl;return 5;}
                ++retries;
            }
            if (loaded) for (std::size_t i=0;i<reachedRim.size();++i) {
                const auto p=water.Particles()[i].position;
                if (body.Local(p).z>=0) reachedRim[i]=true;
                if (!body.Contains(p) && !reachedRim[i]) return 7;
            }
            waterJ=waterJ+body.Read().waterImpulse;
            contactJ=contactJ+body.Read().contactImpulse;
        }
        const auto& r=body.Read();
        const auto q=r.rotation;
        double lowest=1;
        for (double x:{-.075,.075}) for (double y:{-.075,.075}) for (double z:{-.09,0.})
            lowest=std::min(lowest,body.World({x,y,z}).z);
        int inside=0;
        for (const auto& a:water.Particles()) {
            const auto p=a.position;
            if (body.Contains(p)) ++inside;
            if (frame%2==0) {
                word(view,int(std::lround(10000*p.x)));
                word(view,int(std::lround(10000*p.z)));
                view.put(char(std::lround(p.y/.27*240)));
            }
        }
        if (frame%2==0) word(view,65535);
        auto triple=[&](Point3 p){out<<p.x<<','<<p.y<<','<<p.z<<',';};
        out<<frame/60.<<',';
        triple(r.centre*1000);triple(r.velocity);triple(r.omega);
        out<<q.w<<','<<q.x<<','<<q.y<<','<<q.z<<','<<1000*lowest<<',';
        triple(waterJ*60);triple(contactJ*60);
        out<<inside*3.375<<','<<water.Particles().size()<<','<<retries<<'\n';
        if (frame%30==0) std::cout<<mode<<" t "<<frame/60.<<" base "<<lowest<<" inside "<<inside*3.375
            <<" centre depth "<<body.CentreDepth()<<std::endl;
    }
    out.close();view.close();
    return out && view?0:6;
}
