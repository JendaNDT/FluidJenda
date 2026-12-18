#include "FluidJenda/Mixture.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <string>

namespace {
using namespace FluidJenda;
using Path=std::filesystem::path;
void check(bool ok,const char* s) {if (!ok) {std::cerr<<s<<'\n';std::exit(1);}}
struct Case {
    const char* name;
    int side,hz;
    MixStart start;
    double water,other;
    bool stir=false;
};
const Case cases[]={
    {"oil",40,100,MixStart::Stirred,.5,.18},
    {"fine",50,100,MixStart::Stirred,.5,.18},
    {"half",40,200,MixStart::Stirred,.5,.18},
    {"inverted",40,100,MixStart::Inverted,.5,.18},
    {"shake",40,100,MixStart::Layered,.5,.18},
    {"rest",16,100,MixStart::Dissolving,.3,.1},
    {"stir",16,100,MixStart::Dissolving,.3,.1,true},
    {"honey",16,100,MixStart::Dissolving,.318,.082,true},
    {"stirFine",24,100,MixStart::Dissolving,.3,.1,true},
    {"stirHalf",16,200,MixStart::Dissolving,.3,.1,true}
};
MixDrive motion(const Case& c,int step) {
    MixDrive d;
    if (c.start==MixStart::Layered && step<3*c.hz/5) d.tankAcceleration={8,4,-12};
    if (c.stir && step<12*c.hz) d.stir=(step/(2*c.hz))%2?-.048:.048;
    return d;
}
void run(const Path& root,const Case& c,std::ofstream& stats,bool compact)
{
    const bool oil=c.start!=MixStart::Dissolving;
    const int n=c.side,plane=n*n;
    const double d=.1/n;
    Mixture tank;
    PairProfile p;
    check(SelectPair({{},oil?FluidMaterial::Oil():FluidMaterial::Honey()},p)==MixStatus::Ok,"pair");
    check(tank.Start(p,n,c.start,c.water,c.other)==MixStatus::Ok,"initial state");
    const auto path=root/c.name;
    std::filesystem::create_directories(path);
    std::ofstream log(path/"series.csv"),data(path/"slice.bin",std::ios::binary);
    log<<"time_s,water_kg,other_kg,reserve_kg,liquid_ml,mean,variance,overlap_ml,below_ml,flux_m_s,center_mm,drops,largest_mm,pressure_residual_m_s\n"<<std::setprecision(14);
    const auto start=std::chrono::steady_clock::now();
    double worst=0,peak=0,first=-1,mid=0;
    const int seconds=compact?2:60;
    for (int step=0;step<=seconds*c.hz;++step) {
        if (step) check(tank.Step(1./c.hz,motion(c,step-1)),"time step");
        if (step==c.hz) {
            const auto bytes=tank.Save();
            std::ofstream f(path/"state.fjmx",std::ios::binary);
            f.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
            check(!bytes.empty() && f.flush(),"save");
        }
        if (step%(c.hz/10)) continue;
        const double t=double(step)/c.hz;
        const auto a=tank.Totals();
        worst=std::max({worst,std::abs(a.kg.water-c.water),std::abs(a.kg.other+a.kg.reserve-c.other)});
        peak=std::max(peak,a.variance);
        const auto& cells=tank.Cells();
        mid=0;
        for (int k=0;k<tank.Depth();++k) for (int x=0;x<n;++x) {
            const auto& s=cells[k*plane+n*(n/2)+x];
            const double b=oil?s.other/(900*d*d*d):s.other/(s.other+s.water);
            const double r=s.reserve/(s.water+s.other+s.reserve);
            check(b>=0 && b<=1+1.e-10,"fraction");
            if (x==n/2) mid+=oil?s.water/(1000*d*d):0;
            data.put(static_cast<char>(std::lround(255*b)));
            data.put(static_cast<char>(std::lround(255*r)));
        }
        const auto drops=tank.Droplets();
        const bool ok=oil?(a.oilBelow<=2.e-6 && tank.PeakFluxSpeed()<=.001 && std::abs(mid-.05)<=d):
            (a.variance<1.e-5 && a.kg.reserve<1.e-6);
        if (!ok) first=-1;else if (first<0) first=t;
        log<<t<<','<<a.kg.water<<','<<a.kg.other<<','<<a.kg.reserve<<','<<a.volume*1.e6<<','
           <<a.mean<<','<<a.variance<<','<<a.overlap*1.e6<<','<<a.oilBelow*1.e6<<','<<tank.PeakFluxSpeed()
           <<','<<mid*1000<<','<<drops.drops<<','<<drops.largestDropDiameter*1000<<','<<tank.MaxPressureResidual()<<'\n';
    }
    const auto a=tank.Totals();
    check(log.flush() && data.flush() && worst<1.e-9,"export");
    const double duration=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    stats<<c.name<<','<<n<<','<<tank.Depth()<<','<<c.hz<<','<<first<<','<<mid*1000<<','<<tank.PeakFluxSpeed()
         <<','<<a.oilBelow*1.e6<<','<<a.overlap*1.e6<<','<<worst<<','<<a.mean<<','<<peak<<','<<a.variance
         <<','<<a.volume*1.e6<<','<<duration<<std::endl;
}
void optics(const Path& root)
{
    PairProfile pair;
    Mixture tank;
    check(SelectPair({{},FluidMaterial::Oil()},pair)==MixStatus::Ok &&
          tank.Start(pair,40,MixStart::Layered,.5,.18)==MixStatus::Ok,"optical reference");
    std::ofstream out(root/"optics.csv");
    out<<"name,index,abs_r,abs_g,abs_b,scat_r,scat_g,scat_b,t5_r,t5_g,t5_b,t10_r,t10_g,t10_b\n"<<std::setprecision(14);
    auto emit=[&](const std::string& name,OpticalSample s){
        out<<name<<','<<s.index;
        for (auto v:{s.absorption,s.scattering,s.Transmission(.05),s.Transmission(.10)})
            out<<','<<v.x<<','<<v.y<<','<<v.z;
        out<<'\n';
    };
    emit("water",tank.Sample({.05,.05,.03}).fluid.optical);
    emit("oil",tank.Sample({.05,.05,.06}).fluid.optical);
    for (int pct:{10,25,50}) {
        MixProperties p;
        check(SolutionAt(pct*.01,20,p),"solution optics");
        emit("c"+std::to_string(pct),p.optical);
    }
    check(bool(out.flush()),"optics export");
}
void load(const Path& root,const Case& c)
{
    const auto path=root/c.name/"state.fjmx";
    check(std::filesystem::file_size(path)<13*1024*1024,"size");
    std::ifstream input(path,std::ios::binary);
    Mixture::Bytes b(std::istreambuf_iterator<char>(input),{});
    Mixture tank;
    check(tank.Restore(b,6201) && tank.Tick()==std::uint64_t(c.hz) && tank.Side()==c.side && tank.Save()==b,"decode");
    for (int i=c.hz;i<2*c.hz;++i) check(tank.Step(1./c.hz,motion(c,i)),"resume");
    const auto a=tank.Totals();
    check(std::abs(a.kg.water-c.water)<1.e-9 && std::abs(a.kg.other+a.kg.reserve-c.other)<1.e-9,"import mass");
    std::cout<<c.name<<" 2s "<<a.oilBelow*1.e6<<" ml below, variance "<<a.variance<<std::endl;
}
}
int main(int argc,char** argv) {
    if (argc<2 || argc>3) return 1;
    const std::string option=argc==3?argv[2]:"";
    if (option!="" && option!="--quick" && option!="--check") return 1;
    const Path root=argv[1];
    if (option=="--check") {
        for (auto& c:cases) load(root,c);
        return 0;
    }
    std::filesystem::create_directories(root);
    optics(root);
    std::ofstream stats(root/"runs.csv");
    stats<<"name,n,nz,hz,settled_s,center_mm,flux_m_s,below_ml,overlap_ml,worst_kg,mean,peak_var,end_var,liquid_ml,cpu_elapsed_s\n"<<std::setprecision(12);
    for (const auto& c:cases) run(root,c,stats,option=="--quick");
    return stats?0:1;
}
