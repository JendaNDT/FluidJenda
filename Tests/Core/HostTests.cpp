#include "ValleyClock.h"
#include "FluidJenda/Observations.h"
#include <iostream>
#include <cstdlib>

namespace {
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << why << '\n'; std::exit(1);}
}
auto run(int fps)
{
    Lab::Valley scene(2);
    Lab::ValleyClock clock;
    const auto wet=FluidJenda::SampleFlow(scene.field,{19,32,0,0,.1});
    require(wet.Reading && std::abs(wet.Reading->Depth-2.4)<1.e-10,"host initial reading");
    scene.Pulse();
    require(clock.Frame(scene,10.) && scene.tick==0,"paused");
    clock.running=true;
    for (int i=0;i<fps;++i) require(clock.Frame(scene,1./fps),"frame");
    require(scene.tick==10 && scene.field.crossed>0,"T13 step and discharge");
    auto restored=Lab::Valley::Decode(scene.Encode());
    require(restored && restored->Tick() && scene.Tick() && restored->Encode()==scene.Encode(),"host restore");
    require(std::abs(FluidJenda::ReadWaterBudget(scene.field,scene.initial)->residual)<1.e-7,"host budget");
    return scene.Encode();
}
}
int main()
{
    const auto expected=run(30);
    require(run(60)==expected && run(120)==expected,"T13 identical solver after one second");
    Lab::ValleyClock clock{0,true};
    Lab::Valley scene(2);
    scene.Pulse();
    require(clock.Frame(scene,1.) && scene.tick==4 && clock.Frame(scene,0.) && scene.tick==8 &&
            clock.Frame(scene,0.) && scene.tick==10 && scene.Tick() && scene.Encode()==expected,"catch up");
}
