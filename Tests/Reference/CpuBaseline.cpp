#include <string_view>
#include "FluidJenda/Flow.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>

// Isolated CPU kernel measurement. No frame rate or target GPU inference.
namespace {
using Clock=std::chrono::steady_clock;
bool measure(int nx,int ny,bool methodB)
{
    using namespace FluidJenda;
    Flow f(nx,ny,ny==1?80./nx:.5);
    for (int j=0;j<ny;++j) for (int i=0;i<nx/2;++i) f.cells[j*nx+i].water.h=1.;
    const double initial=f.Volume();
    const int warmup=ny==1?10:4, count=ny==1?100:24;
    std::vector<double> times;
    double start=0;
    for (int i=0;i<count+warmup;++i) {
        if (i==warmup) start=f.time;
        const auto before=Clock::now();
        if (!(methodB?f.StepMuscl(f.time+1):f.Step(f.time+1))) return false;
        const auto after=Clock::now();
        if (i>=warmup) times.push_back(std::chrono::duration<double,std::milli>(after-before).count());
    }
    const double error=std::abs(f.Volume()-initial);
    if (!(error<1.e-7)) return false;
    std::sort(times.begin(),times.end());
    std::cout << (methodB?'B':'A') << ',' << nx << ',' << ny << ',' << f.dx << ',' << count << ','
              << f.time-start << ',' << (times[count/2-1]+times[count/2])*.5 << ','
              << times[(count*95+99)/100-1] << ',' << times.back() << ',' << error << '\n';
    return std::cout.good();
}
}
int profileOperations(int argc,char** argv);
int main(int argc,char** argv)
{
    if (argc>1) return std::string_view(argv[1])=="--operations"?profileOperations(argc,argv):1;
    std::cout << "method,nx,ny,dx_m,steps,simulated_s,median_ms,p95_ms,max_ms,volume_error_m3\n";
    for (int n:{640,1280}) for (bool b:{false,true}) if (!measure(n,1,b)) return 1;
    return measure(256,128,false) && measure(512,512,false) && measure(1024,1024,false)?0:1;
}
