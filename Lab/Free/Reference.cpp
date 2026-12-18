#include "FluidJenda/FillSource.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace FluidJenda;
int main(int argc,char** argv)
{
    if (argc!=5) return 2;
    const int target=std::stoi(argv[2]),rate=std::stoi(argv[3]),hz=std::stoi(argv[4]);
    if (target<1 || target>600 || rate<20 || rate>540 || hz<120 || hz>1920 || hz%60) return 2;
    constexpr double tank=.33*.27,bath=.009342;
    Flow grid(2,2,.5*std::sqrt(tank));
    for (auto& c:grid.cells) c.water.h=bath/tank;
    Immersion v;
    VesselGeometry g{.12,.075,.015,.015,1.6};
    const double density=grid.Material().DensityKgM3();
    const double start=(bath+g.dryMass/density)/tank-g.dryMass/(density*g.Area());
    const double dt=1./hz;
    if (!v.Attach(grid,1,1,g,.12)) return 3;
    // Initialize hydrostatic displacement and zero vertical speed.
    for (int i=1;i<=2;++i)
        if (!grid.Advance(i*dt)||!v.Hold(grid,start)) return 4;
    double fed=0;
    std::ofstream out(argv[1]);
    out<<"time_s,delivered_ml,inside_ml,from_bath_ml,base_mm,rim_mm,level_mm,reserve_g,support_N,velocity_m_s,buoyancy_N,first_entry_s,contact_s\n"<<std::setprecision(12);
    double entry=-1,contact=-1;
    const int end=90+(60*target+rate-1)/rate;
    for (int i=0;i<=end;++i) {
        double support=0;
        if (i) for (int k=1;k<=hz/60;++k) {
            const int tick=(i-1)*(hz/60)+k;
            const double time=tick*dt;
            const double due=std::clamp((time-.5)*rate,0.,double(target))*1.e-6;
            fed+=v.Admit(due-fed);
            if (!grid.Advance((tick+2)*dt) || !v.Release(grid)) return 5;
            if (entry<0 && v.Read().inside-fed>1.e-9) entry=time;
            if (contact<0 && v.Read().support>0) contact=time;
            support+=v.Read().support*dt;
            if (std::abs(grid.Volume()+v.Read().inside-bath-fed)>1.e-10) return 6;
        }
        const auto& r=v.Read();
        out<<i/60.<<','<<fed*1.e6<<','<<r.inside*1.e6<<','<<(r.inside-fed)*1.e6<<','<<r.bottom*1000<<','
           <<(r.bottom+g.Height())*1000<<','<<(grid.Volume()+r.displaced)*1000/tank<<','
           <<1000*FlotationReserve(g,r.inside,grid.Material())<<','<<support*60<<','<<r.velocity<<','<<r.buoyancy
           <<','<<entry<<','<<contact<<'\n';
    }
    out.close();
    return out?0:7;
}
