#include "Valley.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {
void require(bool ok, const char* message)
{
    if (!ok) { std::cerr << "FAIL " << message << '\n'; std::exit(1); }
}
void advance(Lab::Valley& v, int ticks)
{
    for (int i=0;i<ticks;++i) {
        require(v.Tick(),"valley step");
        require(std::abs(v.field.Volume()+v.field.lost-v.field.added-v.initial)<1e-7,"volume");
    }
}
int replay(int fps, int resolution)
{
    Lab::Valley v(resolution);
    v.Open(1);
    int close=0, reopen=0;
    for (int frame=1;frame<=55*fps;++frame) {
        const int target=frame*10/fps;
        while(v.tick<target) {
            if (v.tick==200) v.Open(0);
            advance(v,1);
            if (!close && v.routes[0][0].closed) close=v.tick;
            if (close && !reopen && !v.routes[0][0].closed) reopen=v.tick;
        }
    }
    std::cout << "dx " << v.field.dx << " fps " << fps << " close " << close*.1
              << " reopen " << reopen*.1 << " s\n";
    require(close>0 && reopen>close && v.discharge==0,"T07 gate and recovery");
    return close;
}
}

int main()
{
    Lab::Valley v;
    advance(v,20);
    require(v.ford==0 && v.field.crossed==0,"closed dam");
    v.Breach();
    advance(v,15);
    Lab::Valley loaded=v;
    advance(v,220);
    require(v.routes[0][0].closed && v.routes[0][1].closed,"both crossings flooded");
    advance(v,380);
    advance(loaded,600);
    require(v.field.Volume()==loaded.field.Volume() && v.ford==loaded.ford &&
            v.bypass==loaded.bypass && v.breachStart==loaded.breachStart,"T09 state replay");
    for (int p=0;p<2;++p) for (int r=0;r<2;++r)
        require(v.routes[p][r].closed==loaded.routes[p][r].closed &&
                v.routes[p][r].clearFrom==loaded.routes[p][r].clearFrom,"restored hysteresis");
    const int t=replay(30,1);
    require(replay(60,1)==t && replay(120,1)==t,"T13");
    replay(60,2);
}
