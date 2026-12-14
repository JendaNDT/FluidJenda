#include "Forecast.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace
{
using namespace Lab;
void require(bool ok,const char* message)
{
    if (!ok) { std::cerr << "FAIL " << message << '\n'; std::exit(1); }
}

void advance(Valley& v,int n)
{
    for (int i=0;i<n;++i) require(v.Tick(),"actual valley step");
}

void finish(ValleyForecast& forecast)
{
    require(!forecast.Result(0,0),"no partial result");
    for (int i=0;i<RouteForecast::Horizon;++i) require(forecast.Step(),"forecast step");
    require(!forecast.Step() && forecast.Elapsed()==120,"bounded horizon");
    require(!forecast.Result(2,0) && !forecast.Result(1,-1),"reject invalid choice");
}

void replay(const Valley& v)
{
    const auto checkpoint=v.Encode();
    auto copy=Valley::Decode(checkpoint);
    require(copy!=nullptr,"decode checkpoint");
    ValleyForecast forecast(std::move(*copy));
    finish(forecast);
    for (int p=0;p<2;++p) for (int route=0;route<2;++route) {
        const auto* result=forecast.Result(route,p);
        require(result,"missing result");
        Valley actual=v;
        require(actual.StartDrive(route,p),"start actual drive");
        for (int i=0;i<120 && actual.drive.phase==Drive::Moving;++i) advance(actual,1);
        const auto& d=actual.drive;
        const double end=d.phase==Drive::Stopped?d.peakTime:actual.field.time;
        require(d.phase!=Drive::Moving && result->car.phase==d.phase &&
                result->endTime==end && d.peak==result->car.peak && d.wheel==result->car.wheel &&
                d.y==result->car.y && d.peakTime==result->car.peakTime,"forecast versus actual");
    }
    require(checkpoint==v.Encode(),"source checkpoint unchanged");
}

void edgeCases()
{
    Valley v;
    v.Pulse();
    const auto checkpoint=v.Encode();
    ValleyForecast fork(v);
    finish(fork);
    require(v.Encode()==checkpoint,"forecast cannot advance its source");
    require(fork.Result(0,0)->car.phase==Drive::Arrived,"departure ahead of the wave");
    advance(v,10);
    ValleyForecast later(v);
    finish(later);
    require(!v.routes[0][0].closed && later.Result(0,0)->car.phase==Drive::Stopped &&
            later.Result(1,0)->car.phase==Drive::Arrived,"current route versus future");
    replay(v);
    require(v.StartDrive(0,0),"start drive");
    ValleyForecast moving(v);
    require(!moving.Step() && !moving.Result(0,0),"no second departure while moving");
    Valley missing;
    missing.field.cells[9*missing.field.nx+65].solid=true;
    ValleyForecast invalid(missing);
    require(!invalid.Step() && !invalid.Result(0,0),"missing data cannot predict success");
    Valley puddle;
    puddle.field.cells[9*puddle.field.nx+65].water.h=.20;
    ValleyForecast immediate(puddle);
    finish(immediate);
    require(immediate.Result(0,0)->endTime==0 &&
            immediate.Result(0,0)->car.phase==Drive::Stopped &&
            immediate.Result(0,1)->car.phase==Drive::Arrived,"exact limit at departure");
    Valley failed;
    ValleyForecast success(failed);
    failed.field.roughness=-1;
    ValleyForecast broken(failed);
    require(success.Step() && !broken.Step() && !broken.Result(0,1),"failure stays isolated");
}

void timings()
{
    using Clock=std::chrono::steady_clock;
    std::cout << "dx_m,run,seconds,low_B_stopped,low_C_stopped,high_B_stopped,high_C_stopped\n";
    for (int res:{1,2,4}) {
        Valley v(res);
        v.Pulse();
        const auto before=v.Encode();
        for (int rep=1;rep<=3;++rep) {
            const auto start=Clock::now();
            ValleyForecast f(v);
            finish(f);
            const double seconds=std::chrono::duration<double>(Clock::now()-start).count();
            require(before==v.Encode(),"timed prediction left original intact");
            std::cout << v.field.dx << ',' << rep << ',' << seconds;
            for (int p=0;p<2;++p) for (int r=0;r<2;++r)
                std::cout << ',' << (f.Result(r,p)->car.phase==Drive::Stopped);
            std::cout << std::endl;
        }
        // Verify each resolution against four live runs outside the timer.
        replay(v);
    }
}
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--measure") { timings(); return 0; }
    if (argc!=1) return 2;
    edgeCases();
    Valley pulse;
    pulse.Pulse();
    advance(pulse,160);
    replay(pulse); // the scheduled gate closure is inside the forecast
    Valley breach;
    breach.Breach();
    advance(breach,15);
    replay(breach);
    Valley pipe;
    require(pipe.SetRoad(60,true),"elevated road");
    pipe.Ramp(1);
    advance(pipe,5);
    replay(pipe);
    return 0;
}
