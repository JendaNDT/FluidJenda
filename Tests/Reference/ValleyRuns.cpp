// Reference readings for the unmodified B crossing, sampled every 100 ms.
// Emit small summaries for source control, or the full time series with --series.
#include "Valley.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
struct Reading {
    double arrival=-1, peak=0, peakTime=-1;
    void sample(double h,double time) {
        if (arrival<0 && h>=.02) arrival=time;
        if (h>peak) { peak=h; peakTime=time; }
    }
    void print() const { std::cout << ',' << arrival << ',' << peak << ',' << peakTime; }
};

bool run(int resolution, std::string_view mode, bool series)
{
    Lab::Valley v(resolution);
    auto& f=v.field;
    if (mode=="pulse20") v.Pulse();
    if (mode=="breach") v.Breach();
    Reading b,c;
    double maxError=0;
    for (int tick=0;tick<=600;++tick) {
        if (tick && !v.Tick()) return false;
        b.sample(v.ford,f.time);
        c.sample(v.bypass,f.time);
        const double volume=f.Volume();
        const double err=std::abs(volume+f.lost-f.added-v.initial);
        if (!(err<1.e-7)) return false;
        maxError=std::max(maxError,err);
        if (series) std::cout << mode << ',' << f.dx << ',' << f.time << ',' << v.gate << ','
            << v.breachStart << ',' << v.gaugeA << ',' << v.ford << ',' << v.bypass << ','
            << volume << ',' << f.crossed << ',' << f.lost << ',' << err << '\n';
    }
    if (!series) {
        std::cout << mode << ',' << f.dx << ',' << v.initial << ',' << v.gaugeA;
        b.print(); c.print();
        std::cout << ',' << f.crossed << ',' << f.Volume() << ',' << f.lost << ',' << maxError << '\n';
    }
    return mode=="closed" ? b.peak==0 && c.peak==0 && f.crossed==0 : b.arrival>=0 && f.crossed>0;
}
}

int main(int argc, char** argv)
{
    const bool series=argc==2 && std::string_view(argv[1])=="--series";
    if (argc>1 && !series) return 2;
    std::cout << std::setprecision(12);
    if (series) std::cout << "case,dx_m,t_s,opening,breach_start_s,A_m,B_m,C_m,storage_m3,crossed_m3,out_m3,error_m3\n";
    else std::cout << "case,dx_m,initial_m3,A60_m,B02_s,Bmax_m,Bmax_s,C02_s,Cmax_m,Cmax_s,crossed_m3,storage_m3,out_m3,max_error_m3\n";
    for (int res:{1,2}) for (auto mode:{"closed","pulse20","breach"})
        if (!run(res,mode,series)) return 1;
    return 0;
}
