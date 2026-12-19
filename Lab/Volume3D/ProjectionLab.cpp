#include "Tank.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;

bool number(std::string_view s,int& x)
{
    const auto end=s.data()+s.size();
    auto result=std::from_chars(s.data(),end,x);
    return result.ec==std::errc{} && result.ptr==end;
}

bool run(int n,int hz,int seconds)
{
    auto c=VolumeLab::Tank(n).config;
    c.maxDt=1./hz;
    DomainWorld world;
    if (!world.Prepare(c)) return false; // intentionally no analytical pressure seed
    const auto initial=world.AcquireSnapshot();
    const auto start=std::chrono::steady_clock::now();
    VolumeTrial trial;
    VolumeInputs inputs;
    inputs.revision=initial->revision;
    const auto result=world.TryAdvance(seconds,inputs,trial);
    if (!result) {
        std::cerr<<result.reason<<" region="<<result.region<<" cell="<<result.index
                 <<" residual="<<result.residual<<" dt="<<result.recommendedDt<<"\n";
        return false;
    }
    if (!world.Commit(trial)) return false;
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    const auto state=world.AcquireSnapshot();
    const auto* grid=state->Find(1);
    const auto& s=grid->Projection();
    const bool minWorst=std::abs(s.minFloorPa-4905.)>std::abs(s.maxFloorPa-4905.);
    const double wallTime=minWorst ? s.minFloorTime : s.maxFloorTime;
    double wallError=std::abs((minWorst ? s.minFloorPa : s.maxFloorPa)-4905.),pressureError=0;
    for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
        const double wall=1.5*grid->Cell(i,j,0)->pressurePa-.5*grid->Cell(i,j,1)->pressurePa;
        wallError=std::max(wallError,std::abs(wall-4905.));
        for (int k=0;k<n;++k) {
            const double p=std::max(0.,4905.-9810.*(k+.5)/n);
            pressureError=std::max(pressureError,std::abs(grid->Cell(i,j,k)->pressurePa-p));
        }
    }
    const double massError=std::abs(grid->MassKg()-500.);
    std::cout<<std::setprecision(12)<<n<<','<<c.dx<<','<<hz<<','<<state->time<<','<<s.steps<<','
             <<s.minDt<<','<<s.maxDt<<','<<s.iterations<<','<<s.residual<<','<<s.maxDivergenceDt<<','
             <<s.peakSpeed<<','<<s.peakTime<<','<<wallError<<','<<wallTime<<','<<pressureError<<','<<massError<<','
             <<grid->Budget().projectionBytes<<','<<elapsed<<"\n";
    return state->time==seconds && s.hasFloor && s.steps==std::size_t(hz*seconds) && s.iterations>0 &&
           s.residual<=1e-7 && s.maxDivergenceDt<=1e-5 && s.peakSpeed<.001 &&
           massError<=1e-9 && wallError<=49.05 && pressureError<=49.05 &&
           initial->Find(1)->Cell(0,0,0)->pressurePa==0;
}
}

int main(int argc,char** argv)
{
    int n=20,hz=60,seconds=60;
    if (argc!=4 || !number(argv[1],n) || !number(argv[2],hz) || !number(argv[3],seconds) ||
        (n!=20 && n!=40 && n!=80) || (hz!=60 && hz!=120) || seconds<1 || seconds>60) {
        std::cerr<<"Usage: ProjectionLab 20|40|80 60|120 seconds(1..60)\n";
        return 2;
    }
    std::cout<<"N,dx_m,Hz,t_s,steps,minDt_s,maxDt_s,iterations,maxResidual,maxDivDt,"
                "peakSpeedBound_m_s,peakTime_s,maxBottomError_Pa,bottomPeakTime_s,finalCellError_Pa,massError_kg,"
                "workspace_B,elapsed_s\n";
    return run(n,hz,seconds) ? 0 : 1;
}
