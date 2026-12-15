#include "Carry.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace {
using namespace Carry;
void record(std::ostream& out,const Demo& d,int angle)
{
    const auto t=d.Measure();
    out<<d.layers*100<<','<<angle<<','<<d.destination<<','<<d.Time()<<','<<d.cup.local.angle
       <<','<<t.left*1e6<<','<<t.inCup*1e6<<','<<t.air*1e6<<','<<t.right*1e6
       <<','<<d.landed.x<<','<<d.landed.y<<','<<d.landed.z
       <<','<<d.maxVolumeError<<','<<d.maxImpulseError<<'\n';
}
bool run(int layers,int angle,double destination,std::ostream& out)
{
    Demo d;
    if (!d.Reset(layers,destination) || !d.Scoop()) return false;
    record(out,d,angle);
    double peak=0;
    for (int k=0;k<4*Hz;++k) {
        if (!d.Step(angle)) { std::cerr<<"Rejected at "<<k<<'\n';return false; }
        peak=std::max(peak,d.Measure().air);
        if (d.tick%10==0) record(out,d,angle);
    }
    const auto end=d.Measure();
    std::cout<<layers*100<<" ml "<<angle<<" deg. Remaining "<<end.inCup*1e6<<" ml, air "
             <<end.air*1e6<<", received "<<d.dropped*1e6<<", peak "<<peak*1e6
             <<", volume error "<<d.maxVolumeError<<", impulse error "<<d.maxImpulseError<<'\n';
    return d.maxVolumeError<1.e-12 && d.maxImpulseError<1.e-10 &&
           (angle!=120 || (d.liquid.Particles().empty() && std::abs(d.dropped-d.loaded)<1.e-12));
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::filesystem::path root(argv[1]);
    std::filesystem::create_directories(root);
    std::ofstream out(root/"carry.csv");
    out<<std::setprecision(12)
       <<"amount_ml,target_deg,lip_x_m,time_s,actual_deg,left_ml,cup_ml,air_ml,right_ml,"
         "impact_x_Ns,impact_y_Ns,impact_z_Ns,max_volume_error_m3,max_impulse_error_Ns\n";
    for (int layers:{3,5,7}) {
        if (!run(layers,120,.69,out)) return 1;
    }
    for (int angle:{45,75,90}) if (!run(5,angle,.69,out)) return 1;
    for (double x:{.65,.75}) if (!run(5,120,x,out)) return 1;
    out.close();
    return out?0:1;
}
