#pragma once
#include "Channel.h"
#include <cmath>

namespace Lab
{
// Passive vehicle on ford B. Each sample contains four simultaneous depths.
struct Passage {
    struct Sample {
        double time=0, y=Drive::Start;
        Drive::Depths water{};
    };
    Drive car;
    int departure=0;
    bool closed=false;
    int readings=0;
    double startY=Drive::Start;
    Sample last;
    std::array<Sample,4> maxima{};
    std::vector<Sample> trace; // every 0.1 s and the stop, plus maxima on export

    bool Read(const Channel& c)
    {
        const auto& f=c.field;
        Sample next{f.time,car.y,{}};
        for (int k=0;k<4;++k) {
            const double x=car.WheelX(k)-Channel::West, y=car.WheelY(k)-c.top;
            if (!(x>=0 && x<f.nx*f.dx && y>=0 && y<f.ny*f.dx)) return false;
            const int i=static_cast<int>(x/f.dx), j=static_cast<int>(y/f.dx);
            const auto& cell=f.cells[j*f.nx+i];
            if (cell.solid || !std::isfinite(cell.water.h) || cell.water.h<0) return false;
            next.water[k]=cell.water.h;
        }
        for (int k=0;k<4;++k)
            if (!readings || next.water[k]>maxima[k].water[k]) maxima[k]=next;
        ++readings;
        last=next;
        car.Observe(next.water,f.time);
        if (readings==1 || f.time==(c.tick+1)*.1 || car.phase!=Drive::Moving)
            trace.push_back(next);
        return true;
    }

    bool Start(const Channel& c,int profile)
    {
        if (car.phase!=Drive::Idle || profile<0 || profile>1 || c.field.time!=c.tick*.1) return false;
        departure=c.tick;
        closed=c.routes[profile].closed;
        car={Drive::Moving,0,profile,Drive::Start,0,c.field.time,0};
        return Read(c);
    }

    bool Advance(const Channel& c)
    {
        const auto& f=c.field;
        return car.Advance(startY,c.tick*.1,(c.tick+1)*.1,f.time,f.dx,[&]() { return Read(c); });
    }
};
}
