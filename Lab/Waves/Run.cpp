#include "FluidJenda/SurfaceWaves.h"
#include "FluidJenda/Flow.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>

namespace {
using namespace FluidJenda;
constexpr double pi=3.141592653589793,g=9.81;
constexpr int nx=96,ny=64,frames=121;
enum Scene { Drop, Stone, Pair, Wall, Shoal, Wind, Water, Oil, Honey, Float, Count };
struct Setup { const char* name; double length,depth,duration; };
constexpr Setup setups[]={
    {"drop",.12,.025,.21},{"stone",.9,.12,1.5},{"pair",.9,.12,1.35},
    {"wall",.9,.12,1.2},{"shoal",16,.16,13.2},{"wind",.6,.09,1.5},
    {"water",.18,.05,.6},{"oil",.18,.05,.6},{"honey",.18,.05,.6},{"float",.9,.08,2.4}
};

// Linearised hydrostatic restoring force and relative-velocity drag.
// The oscillator is a one-way probe at the centre, with a fixed waterplane.
struct Buoy {
    double z=0,v=0;
    void step(double dt,WaveSample surface) {
        const double a=g/.020*(surface.elevation-z)+12*(surface.verticalSpeed-v);
        v+=a*dt;
        z+=v*dt;
    }
};

// Resolve the bed transition with the conservative variable-depth solver.
// A plane pulse travels along the flume. 10 physical cells per display cell.
struct Flume {
    Flow grid{10*nx,1,16./(10*nx)};
    double initial=0;
    double peaks[4]{},arrival[4]{};
    explicit Flume(double amplitude=.0006) {
        for (int i=0;i<grid.nx;++i) {
            const double x=(i+.5)*grid.dx;
            const double depth=.16-.12*std::clamp((x-6)/2.,0.,1.);
            const double u=(x-2.)/.57;
            const double z=amplitude*std::exp(-.5*u*u);
            grid.cells[i].bed=-depth;
            grid.cells[i].water={depth+z,z*std::sqrt(g*depth),0};
        }
        initial=grid.Volume();
    }
    bool frame(double t,std::vector<double>& z,double& energy) {
        const double width=16.*ny/nx;
        while (grid.time<t) {
            if (!grid.Step(t)) return false;
            const int gauges[]={180,300,600,720};
            for (int i=0;i<4;++i) {
                const auto& c=grid.cells[gauges[i]];
                const double eta=c.water.h+c.bed;
                if (eta>peaks[i]) { peaks[i]=eta;arrival[i]=grid.time; }
            }
        }
        if (std::abs(grid.Volume()-initial)>1.e-10) return false;
        z.assign(nx*ny,0.);
        energy=0;
        for (int i=0;i<grid.nx;++i) {
            const auto& c=grid.cells[i];
            const double eta=c.water.h+c.bed;
            z[i/10]+=eta*.1;
            energy+=500*width*grid.dx*(g*eta*eta+c.water.qx*c.water.qx/c.water.h);
        }
        for (int j=1;j<ny;++j) std::copy_n(z.begin(),nx,z.begin()+j*nx);
        return true;
    }
};

bool run(int scene,std::ostream& out,std::ostream& data) {
    const auto cfg=setups[scene];
    WavePool p;
    p.length=cfg.length;p.width=p.length*ny/nx;p.depth=cfg.depth;
    if (scene==Drop) {p.modesX=80;p.modesY=54;}
    if (scene>=Water && scene<=Honey) {
        p.fluid=scene==Water?FluidMaterial::Water():scene==Oil?FluidMaterial::Oil():FluidMaterial::Honey();
        p.tension=0; // same restoring term, isolate kinematic viscosity
        p.modesX=7;p.modesY=1;
    }
    if (scene==Float) {p.modesX=5;p.modesY=1;}
    SurfaceWaves w;
    Flume flume;
    Buoy buoy;
    if (!w.Reset(p)) return false;
    auto hit=[&](double u,double radius,double impulse) {
        return w.Impact(u*p.length,.5*p.width,radius,impulse);
    };
    if (scene==Drop && !hit(.5,.0025,1.8e-6)) return false;
    if (scene==Stone && !hit(.5,.026,.004)) return false;
    if (scene==Pair && (!hit(.32,.026,.002) || !hit(.68,.026,.002))) return false;
    if (scene==Wall && !hit(.80,.026,.004)) return false;
    if (scene>=Water && scene<=Honey && !w.AddMode(6,0,.00060,0)) return false;
    if (scene==Float && !w.AddMode(4,0,0,.05)) return false;
    const int sub=scene==Wind?6:scene==Float?20:1;
    const double dt=cfg.duration/((frames-1)*sub);
    std::vector<double> z;
    double energy=0,previous=0,mean0=0,maxZ=0,maxBody=0,start=0;
    for (int frame=0;frame<frames;++frame) {
        const double t=cfg.duration*frame/(frames-1);
        WaveSample centre;
        if (scene==Shoal) {
            if (!flume.frame(t,z,energy)) return false;
            centre.elevation=.5*(z[nx/2]+z[nx/2-1]);
        } else {
            for (int tick=0;frame && tick<sub;++tick) {
                const double now=t-(sub-tick-.5)*dt;
                // A moving patch of fluctuating normal stress. This prescribes
                // the gust, not a fully coupled atmosphere or a wind spectrum.
                if (scene==Wind && now<1.) {
                    const double envelope=std::pow(std::sin(pi*now),2);
                    for (int i=0;i<4;++i) {
                        const double x=.05+now*.48;
                        const double pressure=4.*envelope*(1+.65*std::sin(35*now+i));
                        if (!w.Impact(x,(i+.5)*p.width/4,.024,pressure*2*pi*.024*.024*dt)) return false;
                    }
                }
                if (!w.Advance(dt)) return false;
                if (scene==Float) {
                    if (!w.Sample(.5*p.length,.5*p.width,centre)) return false;
                    buoy.step(dt,centre);
                }
            }
            if (!w.Heights(nx,ny,z) || !w.Sample(.5*p.length,.5*p.width,centre)) return false;
            energy=w.EnergyJ();
            if (frame && scene!=Wind && energy>previous*(1+1.e-10)+1.e-18) return false;
        }
        const double mean=std::accumulate(z.begin(),z.end(),0.)/z.size();
        if (!frame) {mean0=mean;start=energy;}
        if (!std::isfinite(energy+mean+buoy.z) || std::abs(mean-mean0)>1.e-10) return false;
        previous=energy;
        const auto bounds=std::minmax_element(z.begin(),z.end());
        maxZ=std::max({maxZ,*bounds.second,-*bounds.first});
        maxBody=std::max(maxBody,std::abs(buoy.z));
        out<<cfg.name<<','<<frame<<','<<t<<','<<p.length<<','<<p.width<<','<<p.depth<<','
           <<energy<<','<<mean<<','<<*bounds.first<<','<<*bounds.second<<','<<centre.elevation
           <<','<<buoy.z<<','<<buoy.v<<'\n';
        // Encode signed heights in 0.25 micrometre steps, little endian.
        for (double value:z) {
            const long code=std::lround(value*4.e6)+32768;
            if (code<0 || code>65535) return false;
            data.put(static_cast<char>(code&255));
            data.put(static_cast<char>(code>>8));
        }
    }
    std::cout<<cfg.name<<" peak_mm "<<maxZ*1000<<" initial_J "<<start<<" end_J "<<energy
             <<" heave_mm "<<maxBody*1000<<std::endl;
    if (scene==Shoal) {
        const double deep=2/(flume.arrival[1]-flume.arrival[0]);
        const double shallow=2/(flume.arrival[3]-flume.arrival[2]);
        std::cout<<"arrival_s";
        for (double value:flume.arrival) std::cout<<' '<<value;
        std::cout<<" speed_m_s "<<deep<<' '<<shallow<<std::endl;
        if (!(std::abs(deep/std::sqrt(g*.16)-1)<.06 && std::abs(shallow/std::sqrt(g*.04)-1)<.06)) return false;
    }
    return maxZ>0 && (scene!=Float || maxBody>.001) && (scene!=Wind || energy>0);
}
}

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    const std::string prefix=argv[1];
    std::ofstream out(prefix+".csv"),data(prefix+".bin",std::ios::binary);
    out<<"scene,frame,time_s,length_m,width_m,depth_m,energy_J,mean_m,min_m,max_m,centre_m,body_m,body_m_s\n"<<std::setprecision(14);
    for (int i=0;i<Count;++i) if (!run(i,out,data)) {std::cerr<<"Failed "<<i<<'\n';return 1;}
    // Keep the larger pulse as a nonlinear sensitivity check. Its crest
    // need not propagate at the infinitesimal-amplitude phase speed.
    Flume larger(.003);
    double energy=0;
    std::vector<double> heights;
    for (int n=0;n<frames;++n)
        if (!larger.frame(setups[Shoal].duration*n/(frames-1),heights,energy)) return 1;
    const auto& a=larger.arrival;
    if (!(a[1]>a[0] && a[3]>a[2])) return 1;
    std::cout<<"shoal_3mm speed_m_s "<<2/(a[1]-a[0])<<' '<<2/(a[3]-a[2])<<std::endl;
    out.close();data.close();
    return out && data?0:3;
}
