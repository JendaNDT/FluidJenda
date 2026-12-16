#include "Measure.h"
#include "FluidJenda/FillSource.h"
#include <iomanip>
#include <iostream>
#include <string>

namespace Probe {
struct Trial {
    ParticleLiquid water;
    FloatingVessel body;
    Gauge gauge;
    std::size_t tank=0;
    int start=0;
    bool fixed=false;

    // Replay the exact v31 path until the switch. No clock or velocity reset.
    bool prepare(int test,PairSeparation rule={}) {
        fixed=test==40 || test==60;
        if (!bath(water,15,true) || !water.SetSeparation(rule)) return false;
        tank=water.Particles().size();
        start=fixed?120:90+test/3;
        FillSource pump;
        if (!fixed && (!body.Start(shape,{.165,.135,.1}) ||
            !body.Start(shape,{.165,.135,.15-body.CentreDepth()},0,0,0,edge,outside) ||
            !pump.Start(test*1.e-6,180.e-6))) return false;
        for (int frame=1;frame<=start;++frame) {
            while (frame/60.-water.Time()>1.e-12) {
                double dt=std::min(1./480,frame/60.-water.Time());
                if (fixed) {
                    const auto smooth=[](double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);};
                    for (;;) {
                        const double f=(water.Time()+dt)*60;
                        const double base=f<36?.06-.01*smooth(f/24):
                            .05+.001*(test-50)*smooth(std::min(f-36,120-f)/36);
                        if (!gauge.cup.Set(shape,{.165,.135,base+shape.Height()},0,edge,outside)) return false;
                        if (water.Step(dt,&gauge.cup)) break;
                        if ((dt*=.5)<1.e-6) return false;
                    }
                } else {
                    while (!body.Step(water,dt,true)) if ((dt*=.5)<1.e-6) return false;
                    if (frame>30 && !pump.Advance(water,body,dt)) return false;
                }
            }
        }
        // v31 recomputes the prescribed pose at every step after the turn.
        return std::abs(water.Volume()*1.e6-9342-(fixed?0:test))<1.e-6 &&
            (!fixed || gauge.cup.Set(shape,{.165,.135,.05+shape.Height()},0,edge,outside));
    }

    bool run(const std::string& file,PairSeparation rule,int speed) {
        if (!water.SetSeparation(rule)) return false;
        const auto initial=body.Read();
        if (!fixed && !body.Start(shape,initial.centre,initial.angle,initial.velocity-.001*speed,
                                initial.speed,edge,outside)) return false;
        std::ofstream out(file),view(file+".bin",std::ios::binary);
        out<<"time_s,strength,distance,base_mm,angle_deg,water_N,density_N,flat_N,corner_N,side_N,"
              "stop_N,below_ml,feed_ml,bath_ml,volume_ml,closest_mm,peak_ratio,rms_mm_s,velocity_mm_s\n"
           <<std::setprecision(12);
        Guard guard;
        const auto& cup=fixed?gauge.cup:body.Boundary();
        if (!guard.check(water,cup)) return false;
        double mean=0;
        for (int frame=0;frame<=144;++frame) {
            double total=0,support=0,flat=0,corner=0,side=0,stop=0;
            const double time=(frame+start)/60.;
            while (time-water.Time()>1.e-12) {
                double dt=std::min(1./480,time-water.Time());
                for (;;) {
                    gauge.flat=gauge.corner=gauge.side=0;
                    if (fixed?water.Step(dt,&gauge):body.Step(water,dt,true)) break;
                    if ((dt*=.5)<1.e-6) return false;
                }
                if (!guard.check(water,cup)) {
                    std::cerr<<file<<" wall check failed at "<<water.Time()<<std::endl;
                    return false;
                }
                total+=water.BoundaryImpulse().z;
                support+=water.BoundaryDensityImpulse().z;
                const double factor=unit*.001/dt;
                flat+=gauge.flat*factor;
                corner+=gauge.corner*factor;
                side+=gauge.side*factor;
                stop+=body.Read().supportForce*dt;
            }
            const Sample s(water,cup,tank);
            const double base=cup.World({0,0,-shape.Height()}).z*1000;
            if (frame>126) mean+=total/.30;
            out<<frame/60.<<','<<rule.strength<<','<<rule.distance<<','<<base<<','
               <<body.Read().angle/rad<<','<<60*total<<','<<60*support<<','<<60*flat<<','
               <<60*corner<<','<<60*side<<','<<60*stop<<','<<s.below*unit<<','<<s.feed*unit
               <<','<<s.bath*unit<<','<<water.Volume()*1.e6<<','<<s.closest<<','<<s.peak<<','
               <<s.rms<<','<<1000*body.Read().velocity<<'\n';
            if (frame%2==0) slice(view,water,tank);
            const bool unstable=s.closest<1.5 || s.rms>300;
            if (unstable || frame==144) {
                std::cout<<file<<" frame "<<frame<<" force "<<mean<<" base "<<base
                         <<" bath "<<s.bath*unit<<" feed "<<s.feed*unit<<" min "<<s.closest
                         <<" rms "<<s.rms<<std::endl;
                break;
            }
        }
        out.close();view.close();
        return out && view;
    }
};
}
int main(int argc,char** argv)
{
    using namespace Probe;
    if (argc<4) return 2;
    const int test=std::stoi(argv[2]);
    if (test!=40 && test!=60 && test!=405 && test!=540 && test!=756) return 2;
    // Independent check without an abrupt switch at t=0. Run the entire
    // fill with the selected law and let the vessel settle without a push.
    const std::string first=argv[3];
    if (first=="initial" || first=="gentle") {
        if (argc!=4 || test<100) return 4;
        const auto rule=first=="initial"?PairSeparation{.42,.8}:PairSeparation{.0042,.9};
        Trial trial;
        const auto file=std::string(argv[1])+"/"+first+"-"+argv[2]+"-0.csv";
        return trial.prepare(test,rule) && trial.run(file,rule,0)?0:5;
    }
    Trial source;
    if (!source.prepare(test)) return 3;
    for (int i=3;i<argc;++i) {
        const std::string key=argv[i];
        PairSeparation rule;
        if (key=="off") rule.strength=0;
        else if (key=="one") rule.strength=.0042;
        else if (key=="ten") rule.strength=.042;
        else if (key=="short") rule.distance=.80;
        else if (key=="soft") rule.strength=.001;
        else if (key!="base") return 4;
        for (int speed:{0,800}) {
            if (source.fixed && speed) continue;
            const auto file=std::string(argv[1])+"/"+key+"-"+argv[2]+"-"+std::to_string(speed)+".csv";
            if (!Trial(source).run(file,rule,speed)) return 5;
        }
    }
}
