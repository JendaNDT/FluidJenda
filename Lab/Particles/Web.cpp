#include "Pour.h"

namespace {
Pour::Demo demo;
float buffer[8+Pour::Count*3];
}

extern "C" {
int jugReset()
{
    return demo.Reset()?1:0;
}

int jugStep(double degrees,int steps)
{
    if (steps<1 || steps>60 || demo.tick>10000000) return 0;
    for (int i=0;i<steps;++i) if (!demo.Step(degrees)) return 0;
    return demo.tick;
}

const float* jugView()
{
    if (demo.liquid.Particles().size()!=Pour::Count) return nullptr;
    auto t=demo.Measure();
    buffer[0]=static_cast<float>(demo.liquid.Time());
    buffer[1]=static_cast<float>(demo.jug.angle);
    buffer[2]=static_cast<float>(t.inside);
    buffer[3]=static_cast<float>(t.between);
    buffer[4]=static_cast<float>(t.below);
    buffer[5]=static_cast<float>(demo.liquid.MassKg());
    buffer[6]=static_cast<float>(Pour::Pivot);
    buffer[7]=static_cast<float>(Pour::Spacing);
    int i=8;
    for (const auto& p:demo.liquid.Particles()) {
        buffer[i++]=static_cast<float>(p.position.x);
        buffer[i++]=static_cast<float>(p.position.y);
        buffer[i++]=static_cast<float>(p.position.z);
    }
    return buffer;
}
}
