#pragma once
#include "Valley.h"
#include <cmath>
#include <utility>

namespace Lab
{
// A time-stamped cross section along both wheel tracks. Retaining only
// these two columns also makes overlapping forecast windows inexpensive.
struct TrackFrame {
    double time=0, dx=0;
    int route=0;
    std::array<std::vector<double>,2> track;

    bool Capture(const FluidJenda::Flow& f,int west,int top,int road)
    {
        if (road<0 || road>1 || top<0 || top>6 || !std::isfinite(f.time) ||
            !(f.dx==1 || f.dx==.5 || f.dx==.25 || f.dx==.125) ||
            f.nx<=0 || f.ny<=0 || f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny) return false;
        route=road;
        dx=f.dx;
        time=f.time;
        const int first=static_cast<int>((6-top)/dx);
        const int count=static_cast<int>(52/dx);
        if (first+count>f.ny) return false;
        Drive drive;
        drive.route=route;
        for (int k=0;k<2;++k) {
            const double x=drive.WheelX(k)-west;
            if (!(x>=0 && x<f.nx*dx)) return false;
            const int i=static_cast<int>(x/dx);
            auto& lane=track[k];
            lane.resize(count);
            for (int j=0;j<count;++j) {
                const auto& c=f.cells[(j+first)*f.nx+i];
                if (c.solid || !std::isfinite(c.water.h) || c.water.h<0) return false;
                lane[j]=std::max(0.,c.water.h-(route?.65:0.));
            }
        }
        return true;
    }

    bool Read(const Drive& car,Drive::Depths& water) const
    {
        if (route!=car.route || !(dx>0)) return false;
        for (int k=0;k<4;++k) {
            const auto& lane=track[k%2];
            const double j=(car.WheelY(k)-6)/dx;
            if (!(j>=0 && j<static_cast<double>(lane.size()))) return false;
            water[k]=lane[static_cast<std::size_t>(j)];
        }
        return true;
    }
};

struct Prediction {
    Drive car;
    Drive::Depths peakSample{}, maxima{};
    double endTime=0;
    double startY=Drive::Start;

    bool Observe(const TrackFrame& frame)
    {
        Drive::Depths water;
        if (!frame.Read(car,water)) return false;
        for (int i=0;i<4;++i) maxima[i]=std::max(maxima[i],water[i]);
        const double before=car.peak;
        car.Observe(water,frame.time);
        if (car.peak>before) peakSample=water;
        if (car.phase!=Drive::Moving) endTime=frame.time;
        return true;
    }
};

// Consume consecutive accepted solver steps for a single departure.
// Each profile stops independently, including a stop at departure.
class RouteForecast {
public:
    static constexpr int Horizon=120;
    bool Start(int departure,const TrackFrame& first)
    {
        if (departure<0 || departure>100000000 || first.time!=departure*.1) return false;
        tick=departure;
        start=departure;
        previous=first.time;
        route=first.route;
        dx=first.dx;
        for (int p=0;p<2;++p) {
            auto& r=result[p];
            r=Prediction{};
            r.car={Drive::Moving,route,p,Drive::Start,0,first.time,0};
            if (!r.Observe(first)) return false;
        }
        return true;
    }

    bool Push(const TrackFrame& frame)
    {
        const double end=(tick+1)*.1;
        if (start<0 || tick>=start+Horizon || frame.route!=route || frame.dx!=dx ||
            !(frame.time>previous && frame.time<=end)) return false;
        for (auto& r:result) {
            if (!r.car.Advance(r.startY,tick*.1,end,frame.time,dx,
                               [&]() {return r.Observe(frame);})) return false;
            if (frame.time==end) r.startY=r.car.y;
        }
        previous=frame.time;
        if (previous==end) ++tick;
        return true;
    }

    bool Ready() const
    {
        return start>=0 && tick==start+Horizon &&
               result[0].car.phase!=Drive::Moving && result[1].car.phase!=Drive::Moving;
    }
    std::array<Prediction,2> result{};
private:
    int tick=0,start=-1,route=0;
    double previous=0,dx=0;
};

// Own an isolated branch of the live simulation. Native callers can pass an
// lvalue to copy it. A browser worker can move in its decoded checkpoint.
class ValleyForecast {
public:
    explicit ValleyForecast(Valley snapshot) : future(std::move(snapshot))
    {
        if (future.drive.phase==Drive::Moving) return;
        for (int road=0;road<2;++road) {
            if (!frame.Capture(future.field,0,0,road) ||
                !routes[road].Start(future.tick,frame)) return;
        }
        valid=true;
    }

    bool Step()
    {
        if (!valid || elapsed>=RouteForecast::Horizon) return false;
        valid=future.Tick([this](const FluidJenda::Flow& f) {
            for (int road=0;road<2;++road) {
                if (!frame.Capture(f,0,0,road) || !routes[road].Push(frame)) return false;
            }
            return true;
        });
        if (!valid) return false;
        ++elapsed;
        return true;
    }

    int Elapsed() const { return elapsed; }

    const Prediction* Result(int route,int profile) const
    {
        if (!valid || elapsed!=RouteForecast::Horizon || !routes[0].Ready() || !routes[1].Ready() ||
            route<0 || route>1 || profile<0 || profile>1) return nullptr;
        return &routes[route].result[profile];
    }

private:
    Valley future;
    TrackFrame frame;
    std::array<RouteForecast,2> routes;
    int elapsed=0;
    bool valid=false;
};
}
