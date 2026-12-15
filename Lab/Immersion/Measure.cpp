#include "Experiment.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace Dip;
bool run(std::ostream* log,std::ostream& summary,Motion m,bool letGo,bool pour,int id)
{
    Experiment d;
    if (!d.Begin(m,letGo)) return false;
    auto& tank=d.tank;
    double peakStage=Water,peakRate=0,minGrip=0,first=-1;
    auto write=[&](){
        if (!log) return;
        const auto& r=tank.body.Read();
        *log<<id<<','<<tank.grid.time<<','<<r.bottom+tank.body.Geometry().Height()<<','<<tank.MeanStage()<<','
           <<tank.grid.Volume()*1.e6<<','<<d.InCup()*1.e6<<','
           <<(d.returning ? d.drops.Volume()-d.InCup():0)*1.e6<<',';
        if (d.returning) *log<<",,,,";
        else *log<<r.inflow*1.e6<<','<<r.displaced*1.e6<<','<<r.buoyancy<<','<<r.grip<<',';
        *log<<d.angle<<','<<d.landed*1.e6<<','<<tank.maxError<<'\n';
    };
    write();
    while (tank.tick<d.end) {
        if (!d.DipStep()) return false;
        const auto& r=tank.body.Read();
        if (r.inflow>0 && first<0) first=r.time;
        peakStage=std::max(peakStage,tank.MeanStage());
        peakRate=std::max(peakRate,r.inflow);
        minGrip=std::min(minGrip,r.grip);
        if (tank.tick%10==0) write();
    }
    const auto final=tank.body.Read();
    if (pour && final.inside>0) {
        if (!d.Pour()) return false;
        while (d.pourTicks<3*Hz) {
            if (!d.PourStep()) return false;
            if (d.pourTicks%10==0) write();
        }
        if (std::abs(d.landed-final.inside)>1.e-12) return false;
    }
    summary<<id<<','<<m.low<<','<<m.travel<<','<<m.dwell<<','<<letGo<<','<<first<<','
           <<peakStage<<','<<peakRate*1.e6<<','<<minGrip<<','<<final.inside*1.e6<<','
           <<final.buoyancy<<','<<final.grip<<','<<final.bottom+tank.body.Geometry().Height()<<','
           <<d.landed*1.e6<<','<<tank.maxError<<'\n';
    return true;
}
}
int main(int argc,char** argv)
{
    if (argc!=2 && !(argc==3 && std::string_view(argv[2])=="--all-pours")) return 2;
    const std::filesystem::path root(argv[1]);
    std::filesystem::create_directories(root);
    const bool all=argc==3;
    std::ofstream log,summary(root/(all?"returns.csv":"runs.csv"));
    if (!all) log.open(root/"tank.csv");
    if (!all) log<<std::setprecision(11)
       <<"id,time_s,rim_m,mean_stage_m,tank_ml,cup_ml,air_ml,inflow_ml_s,displaced_ml,buoyancy_N,grip_N,angle_deg,returned_ml,max_error_m3\n";
    summary<<std::setprecision(11)
           <<"id,low_rim_m,travel_s,dwell_s,released,first_inflow_s,peak_stage_m,peak_rate_ml_s,min_grip_N,load_ml,final_buoyancy_N,final_grip_N,final_rim_m,returned_ml,max_error_m3\n";
    int id=0;
    if (all) {
        for (int mm=50;mm>=-30;mm-=5)
        for (double travel:{.8,1.4,2.4})
        for (double wait:{.2,.6,1.2}) {
            if (!run(nullptr,summary,{(200.+mm)/1000.,travel,wait},false,true,++id)) return 1;
            if (id%9==0) { summary.flush();std::cout<<id<<" runs"<<std::endl; }
        }
        summary.close();
        return summary?0:1;
    }
    for (double z:{.25,.20,.17}) {
        for (double t:{.8,1.4,2.4})
            if (!run(&log,summary,{z,t,.6},false,t==1.4 && z!=.25,++id)) return 1;
        if (!run(&log,summary,{z,1.4,.6},true,false,++id)) return 1;
    }
    for (double wait:{.2,1.2})
        if (!run(&log,summary,{.20,1.4,wait},false,false,++id)) return 1;
    log.close();summary.close();
    std::cout<<id<<" runs\n";
    return log && summary?0:1;
}
