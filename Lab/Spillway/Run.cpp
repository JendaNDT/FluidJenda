#include "Fixture.h"
#include "FluidJenda/Whitewater.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <string>

namespace {
using namespace SpillTest;
using Path=std::filesystem::path;
void snapshot(const Region& r,const Path& file)
{
    auto bytes=r.Save();check(!bytes.empty(),"encode");
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    check(out.flush().good(),"write");
}
Region::Bytes load(const Path& path)
{
    check(std::filesystem::file_size(path)<96*1024*1024,"size");
    std::ifstream input(path,std::ios::binary);
    return Region::Bytes(std::istreambuf_iterator<char>(input),{});
}
void resume(const Path& root,int index,int factor,int rate)
{
    const auto folder=root/std::to_string(index);
    Rig rig(factor,rate);
    const auto pool=load(folder/"pool.fjrg"),top=load(folder/"upper.fjrg");
    check(rig.pool.RestoreSpillway(rig.top,pool,top,6101) &&
          rig.pool.tick==std::uint64_t(rate*4/5) && rig.pool.Save()==pool && rig.top.Save()==top,
          "import");
    while (rig.pool.tick<std::uint64_t(rate*4)) rig.step();
    check(rig.pool.drops->Particles().empty() && rig.pool.foam->Bubbles().empty() &&
          rig.pool.foam->Area()>0 && std::abs(rig.pool.Volume()-.08109)<1.e-11,"import balance");
    std::cout<<"import "<<index<<" area_cm2 "<<rig.pool.foam->Area()*1.e4<<" returned_ml "
             <<(rig.pool.Volume()-.081)*1.e6<<'\n';
}
void run(const Path& dir,int index,int factor,int rate,std::ofstream& stats)
{
    const auto folder=dir/std::to_string(index);
    std::filesystem::create_directories(folder);
    std::ofstream rows(folder/"flow.csv"),dots(folder/"points.csv"),cells(folder/"surface.csv"),
                  events(folder/"events.csv");
    rows<<"frame,time_s,upper_ml,flying_ml,landed_ml,error_ml,foam_cm2,air,spray,water,groups,largest,isolated,top_m,level_m,vented_ml,saturated_cm2\n"<<std::setprecision(15);
    dots<<"frame,kind,x,y,z,radius\n"<<std::setprecision(10);
    cells<<"frame,column,row,coverage,haze,brightening\n"<<std::setprecision(9);
    events<<"tick,time_s,id,source,x,y,z,mass_kg,pressure_Ns\n"<<std::setprecision(14);
    Rig rig(factor,rate);Whitewater viewer;
    double worst=0,peakArea=0,first=0,last=0;
    std::size_t peakAir=0,impacts=0;
    const auto start=std::chrono::steady_clock::now();
    for (int step=0;step<=60*rate;++step) {
        const auto& r=rig.pool;
        if (step) {
            rig.step();
            viewer.Observe(r);
            for (const auto& e:r.lastEvents) if (e.tick==r.tick) {
                if (!impacts) first=e.time;
                last=e.time;++impacts;
                events<<step<<','<<e.time<<','<<e.id<<','<<r.inlet<<','<<e.position.x<<','<<e.position.y<<','
                      <<e.position.z<<','<<e.mass<<','<<e.pressure<<'\n';
            }
        }
        if (step==rate*4/5) {
            snapshot(r,folder/"pool.fjrg");snapshot(rig.top,folder/"upper.fjrg");
        }
        const double err=(rig.top.Volume()+r.Volume()-rig.initial)*1.e6;
        worst=std::max(worst,std::abs(err));
        peakArea=std::max(peakArea,r.foam->Area());
        peakAir=std::max(peakAir,r.foam->Bubbles().size());
        if (step%(rate/30) || (step>6*rate && step!=60*rate)) continue;
        const int frame=step/(rate/30);
        const auto f=viewer.Read(r,1024);
        const auto link=MeasureStream(*r.drops);
        const auto& a=r.foam->Balance();
        const double total=r.foam->Area()+a.dried+a.decayed+a.saturated;
        check(std::abs(total-a.generated-a.returned)<1.e-10,"foam area");
        rows<<frame<<','<<double(step)/rate<<','<<rig.top.Volume()*1.e6<<','<<r.drops->Volume()*1.e6
            <<','<<(r.grid->Volume()-.081)*1.e6<<','<<err<<','<<r.foam->Area()*1.e4<<','<<f.air.size()
            <<','<<f.spray.size()<<','<<r.particleIds.size()<<','<<link.components<<','<<link.largest<<','<<link.isolated
            <<','<<rig.top.origin.z+rig.top.grid->cells[0].water.h<<','<<r.grid->cells[0].water.h
            <<','<<a.vented*1.e6<<','<<a.saturated*1.e4<<'\n';
        const auto point=[&](char kind,Point3 p,double radius) {
            dots<<frame<<','<<kind<<','<<p.x<<','<<p.y<<','<<p.z<<','<<radius<<'\n';
        };
        for (const auto& q:r.drops->Particles()) point('w',q.position,.5*r.drops->Spacing());
        for (const auto& q:f.air) point('a',q.position,q.radius);
        for (const auto& q:f.spray) point('s',q.position,q.radius);
        for (std::size_t i=0;i<f.cells.size();++i) {
            const auto& c=f.cells[i];
            if (c.coverage>1.e-6 || c.haze>1.e-6) cells<<frame<<','<<i%r.grid->nx<<','<<i/r.grid->nx
                <<','<<c.coverage<<','<<c.haze<<','<<c.brightening<<'\n';
        }
    }
    const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    check(rows.flush() && events.flush() && cells.flush() && dots.flush(),"CSV");
    check(impacts==std::size_t(90*factor*factor*factor) && rig.pool.particleIds.empty() &&
        rig.pool.foam->Bubbles().empty() && std::abs(rig.pool.Volume()-.08109)<1.e-11,"return");
    stats<<index<<','<<rate<<','<<factor<<','<<impacts<<','<<first<<','<<last<<','<<worst<<','
         <<peakArea*1.e4<<','<<peakAir<<','<<rig.pool.foam->Balance().saturated*1.e4<<','
         <<rig.pool.foam->Balance().vented*1.e6<<','<<seconds<<std::endl;
}
}
int main(int argc,char** argv)
{
    if (argc==3 && std::string(argv[1])=="--check") {
        resume(argv[2],0,1,1200);resume(argv[2],1,2,1200);resume(argv[2],2,1,2400);
        return 0;
    }
    if (argc!=2) return 1;
    Path root=argv[1];
    std::filesystem::create_directories(root);
    std::ofstream stats(root/"runs.csv");
    stats<<"run,hz,factor,impacts,first_s,last_s,max_error_ml,peak_foam_cm2,peak_air,saturated_cm2,vented_ml,elapsed_s\n"<<std::setprecision(12);
    run(root,0,1,1200,stats);run(root,1,2,1200,stats);run(root,2,1,2400,stats);
    return stats?0:1;
}
