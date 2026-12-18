#include "FluidJenda/SurfaceExchange.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
using namespace FluidJenda;
namespace {
void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
constexpr double h=.12;
struct Trial {
    Flow grid{90,60,.01};
    ParticleLiquid liquid;
    SurfaceWaves waves;
    SurfaceExchange transfer;
    int hits=0;
    double z=0,v=0,peak=0,arrival=0,maxError=0,maxBody=0;
    std::vector<double> history;
    Trial(int count,double height,int detail) {
        ParticleSettings settings;
        settings.spacing=.01;
        settings.upper={.91,.61,.4};
        for (auto& c:grid.cells) c.water.h=h;
        check(waves.Reset({.9,.6,h,48*detail,32*detail}),"wave pool");
        check(liquid.Prepare(settings),"domain");
        for (int i=0;i<count;++i) {
            const Point3 p{.275+.045*(i%5),.305+.085*(i/5),h+liquid.ContactRadius()+height-.015*i};
            check(liquid.Inject({p,{}}),"drop");
        }
    }
    void balance() {
        const double err=std::abs(grid.MassKg()+1000*liquid.Volume()-64.8-.001*(hits+liquid.Particles().size()));
        check(err<1.e-9,"water mass");
        maxError=std::max(maxError,err);
    }
    PoolReading gauge(double x) const {
        PoolReading r;
        check(transfer.ReadPool(grid,waves,{x,.305,h},r) && r.status==PoolStatus::Coupled,"sample");
        return r;
    }
    void step(double dt,int scene,std::ostream* events) {
        check(liquid.Step(dt) && waves.Advance(dt),"time step");
        // Exactly uniform resting base. No external forcing or horizontal discharge.
        grid.time=liquid.Time();
        std::vector<std::size_t> ids;
        for (std::size_t i=0;i<liquid.Particles().size();++i) {
            const auto p=liquid.Particles()[i].position;
            PoolReading r;
            check(transfer.ReadPool(grid,waves,p,r),"contact");
            if (p.z<=r.Height()+liquid.ContactRadius()) ids.push_back(i);
        }
        if (!ids.empty()) {
            ImpactReport report;
            check(transfer.LandWaves(grid,liquid,ids,waves,report) &&
                  report.status==PoolStatus::Coupled && report.waveDeltaJ<=report.budgetJ &&
                  report.gridDeltaJ+report.waveDeltaJ<=report.incomingJ+1.e-12,"transaction");
            for (const auto& e:report.events) {
                ++hits;
                history.insert(history.end(),{report.time,e.position.x,e.position.y,e.pressureNs,report.waveDeltaJ});
                if (events) *events<<scene<<','<<hits<<','<<report.time<<','<<e.position.x<<','<<e.position.y
                    <<','<<e.position.z<<','<<e.approach<<','<<e.pressureNs<<','<<report.receipt.momentum.z
                    <<','<<report.incomingJ<<','<<report.gridDeltaJ<<','<<report.budgetJ<<','<<report.waveDeltaJ
                    <<','<<report.gain<<'\n';
            }
            balance();
        }
        const auto r=gauge(.535);
        v+=dt*(9.81/.020*(r.Height()-h-z)+12*(r.wave.verticalSpeed-v));
        z+=dt*v;
        maxBody=std::max(maxBody,std::abs(z));
        peak=std::max(peak,std::abs(r.wave.elevation));
        if (!arrival && std::abs(r.wave.elevation)>=1.e-6) arrival=grid.time;
        check(std::isfinite(z+v),"buoy");
    }
};

void replay() {
    std::vector<double> expected;
    for (int fps:{30,60,120}) {
        Trial t(10,.2,1);
        std::vector<double> restoredHistory;
        double restoredZ=0,restoredEnergy=0;
        for (int frame=0;frame<fps;++frame) {
            for (int j=0;j<600/fps;++j) t.step(1./600,0,nullptr);
            if (frame+1==fps/10) {
                Trial restored=t;
                for (int j=0;j<540;++j) restored.step(1./600,0,nullptr);
                restored.balance();
                check(restored.hits==10,"restored impacts");
                restoredHistory=restored.history;
                restoredZ=restored.z;
                restoredEnergy=restored.waves.EnergyJ();
            }
        }
        check(t.hits==10 && t.history==restoredHistory && t.z==restoredZ && t.waves.EnergyJ()==restoredEnergy,"restore");
        t.history.push_back(t.z);
        t.history.push_back(t.waves.EnergyJ());
        if (expected.empty()) expected=t.history;
        check(t.history==expected,"frame rate");
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::filesystem::path dir(argv[1]);
    std::filesystem::create_directories(dir);
    std::ofstream rows(dir/"impact.csv"),events(dir/"events.csv"),air(dir/"air.csv"),
        fields(dir/"impact.bin",std::ios::binary),summary(dir/"summary.csv"),local(dir/"local.csv");
    rows<<"scene,frame,time_s,base_m,hit_m,wall_m,float_m,body_m,energy_J,hits,air_ml,error_kg\n"<<std::setprecision(16);
    events<<"scene,id,time_s,x_m,y_m,z_m,approach_m_s,pressure_Ns,support_Ns,input_J,grid_J,budget_J,wave_J,gain\n"<<std::setprecision(16);
    air<<"scene,frame,id,x_m,y_m,z_m\n"<<std::setprecision(16);
    summary<<"scene,hz,detail,hits,rise_m,peak_float_wave_m,arrival_s,peak_body_m,error_kg,energy2_J,energy60_J\n"<<std::setprecision(16);
    const int counts[]={1,10,1,0,1,1};
    for (int k=0;k<6;++k) {
        const int hz=k==4?1200:600,detail=k==5?2:1;
        Trial t(counts[k],k==2?.05:.2,detail);
        for (int step=0;step<=2*hz;++step) {
            if (step) t.step(1./hz,k,&events);
            if (step%(hz/60)!=0 || k>=4) continue;
            const int n=step/(hz/60);
            t.balance();
            const auto r=t.gauge(.535);
            const auto wall=t.gauge(0);
            check(std::abs(wall.wave.slopeX)<1.e-12,"wall reflection");
            rows<<k<<','<<n<<','<<t.grid.time<<','<<r.base-h<<','<<t.gauge(.275).wave.elevation<<','
                <<wall.wave.elevation<<','<<r.wave.elevation<<','<<t.z<<','<<t.waves.EnergyJ()<<','
                <<t.hits<<','<<t.liquid.Volume()*1.e6<<','<<t.maxError<<'\n';
            for (const auto& a:t.liquid.Particles()) {
                const auto p=a.position;
                air<<k<<','<<n<<','<<1+std::lround((p.x-.275)/.045)+5*std::lround((p.y-.305)/.085)<<','
                    <<p.x<<','<<p.y<<','<<p.z-h<<'\n';
            }
            std::vector<double> values;
            check(t.waves.Heights(96,64,values),"height");
            double sum=0;
            for (double value:values) {
                sum+=value;
                const float f=static_cast<float>(value);
                fields.write(reinterpret_cast<const char*>(&f),sizeof(f));
            }
            check(std::abs(sum)<1.e-10,"zero volume modes");
        }
        const double rise=t.grid.cells.front().water.h-h,energy=t.waves.EnergyJ();
        check(t.hits==counts[k] && std::abs(rise-counts[k]*1.e-6/.54)<1.e-13,"mean rise");
        check(counts[k]?t.arrival>0 && t.peak>0 && t.maxBody>0:t.peak==0 && energy==0 && t.maxBody==0,"response");
        for (int j=0;j<580;++j) {
            check(t.waves.Advance(.1) && t.liquid.Step(.1) && t.waves.EnergyJ()<=energy+1.e-12,"passive 60s");
            t.grid.time=t.liquid.Time();
        }
        t.balance();
        summary<<k<<','<<hz<<','<<detail<<','<<t.hits<<','<<rise<<','<<t.peak<<','<<t.arrival<<','
            <<t.maxBody<<','<<t.maxError<<','<<energy<<','<<t.waves.EnergyJ()<<std::endl;
    }
    // Same 1 ml, local v23 transfer. Only Flow evolves here.
    Trial alt(1,.2,1);
    ExchangeReceipt batch;
    local<<"time_s,local_m,float_m\n"<<std::setprecision(16);
    for (int j=1;j<=1200;++j) {
        check(alt.liquid.Step(1./600) && alt.grid.Advance(alt.liquid.Time()),"local step");
        if (!alt.hits && alt.liquid.Particles()[0].position.z<=h+alt.liquid.ContactRadius()) {
            check(alt.transfer.Land(alt.grid,alt.liquid,{0},batch),"local");
            ++alt.hits;
        }
        alt.balance();
        local<<alt.grid.time<<','<<alt.grid.cells[30*90+27].water.h-h<<','<<alt.grid.cells[30*90+53].water.h-h<<'\n';
    }
    check(alt.hits==1,"local impact");
    replay();
    check(rows.flush() && events.flush() && air.flush() && fields.flush() && summary.flush() && local.flush(),"write");
}
