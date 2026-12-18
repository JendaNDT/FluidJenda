#include "Cases.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>

namespace {
using namespace ThermalLab;
using Path=std::filesystem::path;
void check(bool ok,const char* message)
{
    if (!ok) {std::cerr<<message<<'\n';std::exit(1);}
}
ThermalChamber::Bytes read(const Path& file)
{
    check(std::filesystem::file_size(file)==ThermalChamber::StateBytes,"length");
    std::ifstream in(file,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}
void save(const Path& file,const ThermalChamber& a)
{
    const auto b=a.Save();
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));
    check(!b.empty() && out.flush(),"write");
}
void run(const Path& dir,int mode,int hz,bool resume)
{
    ThermalChamber a;
    std::ofstream csv,events;
    const auto state=dir/"half.fjht";
    if (resume) {
        const auto bytes=read(state);
        check(a.Restore(bytes,6301) && a.Save()==bytes && a.Tick()==unsigned(30*hz),"load");
    } else {
        check(a.Reset(setup(mode))==HeatStatus::Ok,"start");
        std::filesystem::create_directories(dir);
        csv.open(dir/"series.csv");
        events.open(dir/"events.csv");
        events<<"id,tick,time_s,kind,kg,heat_J,impulse_Ns\n"<<std::setprecision(16);
        csv<<"time_s,water_K,body_K,ice_g,liquid_g,vapor_g,film_g,mist_g,near_g,far_g,rh,ice_mm,level_mm,open_fraction,"
              "density,viscosity,heater_J,ambient_J,body_J,lid_J,evap_g,boil_g,dew_g,return_g,exit_g,exit_J,"
              "energy_J,error_J,error_kg,throughput_J\n"<<std::setprecision(16);
    }
    const char* labels[]={"freeze","melt","evaporate","boil","condense","drip","exhaust"};
    double worstJ=0,worstKg=0;
    for (int step=resume?30*hz:0;step<=60*hz;++step) {
        if (step>0 && (!resume || step>30*hz)) {
            check(a.Step(1./hz,drive(mode,step-1,hz)),"step");
            if (!resume) for (const auto& e:a.Events())
                events<<e.id<<','<<e.tick<<','<<e.seconds<<','<<labels[int(e.kind)]<<','<<e.kg<<','<<e.joules<<','<<e.impulseNs<<'\n';
        }
        const auto s=a.Sample();
        worstJ=std::max(worstJ,std::abs(s.errorJ));
        worstKg=std::max(worstKg,std::abs(s.errorKg));
        check(worstKg<1.e-9 && worstJ<1.e-6,"budget");
        if (resume) continue;
        if (step==30*hz) save(state,a);
        if (step%(hz/10)) continue;
        const auto& b=s.ledger;
        csv<<double(step)/hz<<','<<s.waterK<<','<<s.bodyK<<','<<s.iceKg*1000<<','<<s.liquidKg*1000<<','
           <<s.vaporKg*1000<<','<<s.filmKg*1000<<','<<s.mistKg*1000<<','<<s.gasNearKg*1000<<','<<s.gasFarKg*1000<<','<<s.humidity<<','
           <<s.surface.iceDepthM*1000<<','<<s.surface.levelM*1000<<','<<s.surface.flowFactor<<','<<s.liquid.density
           <<','<<s.liquid.viscosity<<','<<b.heaterJ<<','<<b.ambientJ<<','<<b.bodyToPoolJ<<','<<b.lidJ<<','
           <<b.evaporatedKg*1000<<','<<b.boiledKg*1000<<','<<b.condensedKg*1000<<','<<b.returnedKg*1000<<','
           <<b.exhaustKg*1000<<','<<b.exhaustJ<<','<<s.energyJ<<','<<s.errorJ<<','<<s.errorKg<<','<<b.throughputJ<<'\n';
    }
    if (!resume) {
        check(csv.flush() && events.flush(),"csv");
        save(dir/"end.fjht",a);
    } else {
        ThermalChamber b;
        check(b.Restore(read(dir/"end.fjht"),6301) && b.Tick()==a.Tick(),"end");
        const auto x=a.Sample(),y=b.Sample();
        check(std::abs(x.waterK-y.waterK)<1.e-7 && std::abs(x.energyJ-y.energyJ)<1.e-5 &&
              std::abs(x.ledger.returnedKg-y.ledger.returnedKg)<1.e-9 &&
              std::abs(x.vaporKg-y.vaporKg)<1.e-9,"replay");
    }
    std::cout<<names[mode]<<' '<<hz<<" Hz "<<worstKg<<" kg "<<worstJ<<" J\n";
}
}
int main(int argc,char** argv)
{
    if (argc<2 || argc>3 || (argc==3 && std::string(argv[2])!="--check")) return 1;
    for (int i=0;i<ThermalLab::Count;++i)
        for (int hz:{20,40}) run(std::filesystem::path(argv[1])/(std::string(ThermalLab::names[i])+std::to_string(hz)),i,hz,argc==3);
}
