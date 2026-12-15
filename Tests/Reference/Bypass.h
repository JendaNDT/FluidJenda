#pragma once
#include "Valley.h"
#include <cmath>

// Diagnostic only. Sample the bypass on both grids at the same physical
// times and positions. The water step itself is never shortened for a probe.
namespace Bypass
{
constexpr int First=540, Last=600, PerTick=40, Duration=120*PerTick;
constexpr double Deck=.65;
using Reading=std::array<double,3>; // cell, bilinear depth, aligned 25 cm area
using Sample=std::array<Reading,4>; // FL, FR, RL, RR

// Only alter the initially dry reach downstream of the dam. Keep the
// reservoir, crest faces and breach schedule on the original fine grid.
inline bool InheritBed(Lab::Valley& v)
{
    auto& f=v.field;
    if (f.dx!=.125 || f.section!=288 || f.time!=0 || v.tick || v.roadCm ||
        v.culvert || v.breachStart>=0) return false;
    for (int j=0;j<f.ny;++j) for (int i=f.section;i<f.nx;++i) {
        const auto& c=f.cells[j*f.nx+i];
        if (c.solid || c.water.h!=0 || c.water.qx!=0 || c.water.qy!=0) return false;
    }
    for (int j=0;j<f.ny;j+=2) for (int i=f.section;i<f.nx;i+=2) {
        const double bed=Lab::RiverBed((i+1)*f.dx,(j+1)*f.dx);
        for (int dj=0;dj<2;++dj) for (int di=0;di<2;++di)
            f.cells[(j+dj)*f.nx+i+di].bed=bed;
    }
    return true;
}

// Retain the two metres around the vehicle, not a second full valley.
struct Strip {
    int res=0;
    double time=0;
    std::vector<double> depths;

    bool Capture(const FluidJenda::Flow& f,int west=0)
    {
        if (f.dx!=.25 && f.dx!=.125) return false;
        res=f.dx==.25?4:8;
        if (west<0 || west>101 || f.nx!=(Lab::Valley::Width-west)*res ||
            f.ny!=Lab::Valley::Height*res ||
            !std::isfinite(f.time)) return false;
        time=f.time;
        depths.resize(2*res*f.ny);
        for (int j=0;j<f.ny;++j) for (int i=0;i<2*res;++i) {
            const auto& c=f.cells[j*f.nx+(101-west)*res+i];
            if (c.solid || !std::isfinite(c.water.h) || c.water.h<0) return false;
            depths[j*2*res+i]=c.water.h;
        }
        return true;
    }

    // x relative to the west edge of the strip, y from the map origin.
    // Integer centimetres make cell-face ties independent of accumulated
    // position error. A face belongs to the cell on its positive side.
    Reading Read(int xCm,int yCm) const
    {
        const auto h=[&](int i,int j){return depths[j*2*res+i];};
        const int x=xCm*res,y=yCm*res;
        const double cell=h(x/100,y/100);
        const int i=(x-50)/100,j=(y-50)/100;
        const double u=(x-50)%100*.01,v=(y-50)%100*.01;
        const double linear=(1-v)*((1-u)*h(i,j)+u*h(i+1,j))+
                                 v*((1-u)*h(i,j+1)+u*h(i+1,j+1));
        double area=cell;
        if (res==8) {
            const int a=x/200*2,b=y/200*2;
            area=.25*(h(a,b)+h(a+1,b)+h(a,b+1)+h(a+1,b+1));
        }
        return {cell,linear,area};
    }
};

inline bool Measure(const Strip& from,const Strip& to,double time,int elapsed,Sample& result)
{
    if (!from.res || from.res!=to.res || !(from.time<=time && time<=to.time) ||
        elapsed<0 || elapsed>Duration) return false;
    const double alpha=to.time==from.time?0:(time-from.time)/(to.time-from.time);
    Lab::Drive car;
    car.route=1;
    car.y=Lab::Drive::Start+Lab::Drive::Speed*elapsed/(10*PerTick);
    for (int k=0;k<4;++k) {
        const int x=static_cast<int>(std::lround(100*(car.WheelX(k)-101)));
        const int y=static_cast<int>(std::lround(100*car.WheelY(k)));
        if (x<13 || x>187 || y<13 || y>Lab::Valley::Height*100-13) return false;
        // Interpolate at the SAME wheel position in the two water states,
        // then subtract the deck and clip. Do not mix moving probe values.
        const auto left=from.Read(x,y),right=to.Read(x,y);
        for (int m=0;m<3;++m)
            result[k][m]=std::max(0.,left[m]+alpha*(right[m]-left[m])-Deck);
    }
    return true;
}
}
