#include "Valley.h"
#include <memory>

namespace
{
std::unique_ptr<Lab::Valley> sim, snapshot;
double metrics[16];
float map[256*128*4];
}

extern "C"
{
void reset(int resolution)
{
    sim=std::make_unique<Lab::Valley>(resolution);
    snapshot.reset();
}
int advance(int n)
{
    for(int i=0;i<n;++i) if (!sim->Tick()) return 0;
    return 1;
}
void gate(int percent) { sim->Open(percent/100.); }
void breach() { sim->Breach(); }
void save() { snapshot=std::make_unique<Lab::Valley>(*sim); }
void restore() { if (snapshot) sim=std::make_unique<Lab::Valley>(*snapshot); }
const double* measure()
{
    const auto& v=*sim;
    metrics[0]=v.field.time;
    metrics[1]=v.gaugeA;
    metrics[2]=v.ford;
    metrics[3]=v.bypass;
    metrics[4]=v.field.Volume();
    metrics[5]=v.field.lost;
    metrics[6]=v.initial;
    metrics[7]=v.discharge;
    metrics[8]=v.gate;
    metrics[9]=v.breachStart;
    for(int p=0;p<2;++p) for(int r=0;r<2;++r) metrics[10+p*2+r]=v.routes[p][r].closed;
    metrics[14]=static_cast<double>(v.field.steps);
    metrics[15]=v.field.added;
    return metrics;
}
const float* terrain()
{
    float* dest=map;
    for(const auto& c:sim->field.cells) {
        const auto w=c.water;
        *dest++=static_cast<float>(c.bed);
        *dest++=static_cast<float>(w.h);
        *dest++=static_cast<float>(w.h>.002?w.qx/w.h:0.);
        *dest++=static_cast<float>(w.h>.002?w.qy/w.h:0.);
    }
    return map;
}
}
