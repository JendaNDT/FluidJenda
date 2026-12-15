#include "Underpass.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace FluidJenda;
namespace {
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << why << '\n'; std::exit(1);}
}
bool near(double a,double b) { return std::abs(a-b)<1.e-8; }
Lab::Underpass run(int mode,int rate,bool high=false,bool valve=false,bool pump=false)
{
    Lab::Underpass s(mode,rate,high,valve,pump);
    for (int i=0;i<300;++i) {
        require(s.Next(),"advance");
        require(s.water.surface>=0 && s.water.shaft>=0 && s.water.soil>=0 &&
                near(s.water.Residual(s.initial),0),"conservation");
        if (i==116) {
            auto copy=s;
            for (int t=copy.tick;t<300;++t) require(copy.Next(),"resume");
            auto fast=s;
            while (fast.tick<300) require(fast.Next(),"fast forward");
            require(fast.Read()==copy.Read(),"identical state");
        }
    }
    require(!s.Next(),"end of scenario");
    return s;
}
}
int main()
{
    for (int rate:{0,30,60}) {
        const auto s=run(0,rate);
        require(near(s.water.surface,27-.3*rate),"T12 capacity");
    }
    const auto flat=run(0,60),pulse=run(1,60);
    require(near(flat.maximum,9) && near(flat.above,0) && near(pulse.water.surface,9) &&
            near(pulse.maximum,18) && near(pulse.above,150),"T22 peak and wet duration");
    const auto dry=run(2,60),wet=run(3,60);
    require(near(dry.water.rain,27) && near(wet.water.rain,27) && near(wet.water.soil,35.88) &&
            near(dry.water.soil,10.68) && wet.maximum>dry.maximum,"soil saturation");
    const auto high=run(3,60,true),flap=run(3,60,true,true),motor=run(3,60,true,true,true);
    require(near(high.water.reverse,7.2) && flap.water.reverse==0 && high.maximum>flap.maximum &&
            motor.maximum<flap.maximum && motor.water.pumped>0,"backwater and pump");
    DrainageInput in;
    DrainageState w;
    in.ground=1500;in.roof=500;in.rain=.024/3600;in.coverage=.5;
    require(Drain(w,in,900) && near(w.surface,6),"partial rainfall without double counting");
    in.grate=1;in.pipe=.1;in.rain=0;in.shaftCapacity=1;
    require(Drain(w,in,2) && w.limit==DrainLimit::Network && near(w.surface,4.8),"full shaft");
    in.grate=0;
    require(Drain(w,in,1) && w.limit==DrainLimit::Grate,"closed grate");
    in.backwater=true;
    require(Drain(w,in,10) && w.limit==DrainLimit::River && near(w.Residual(0),0),"reverse overflow");
    const auto start=w.Stored();
    in.pipe=std::numeric_limits<double>::quiet_NaN();
    require(!Drain(w,in,1) && start==w.Stored(),"atomic rejection");
    for (int mode=0;mode<4;++mode) for (int rate:{0,30,60,90,120}) for (int i=0;i<8;++i)
        run(mode,rate,i&1,i&2,i&4);
}
