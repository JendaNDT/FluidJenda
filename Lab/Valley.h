#pragma once
#include "FluidJenda/Flow.h"

namespace Lab
{
struct Closure {
    bool closed = false;
    double clearFrom = -1;
    void Update(double depth, double limit, double time);
};

class Valley {
public:
    explicit Valley(int resolution = 1);
    FluidJenda::Flow field;
    double initial = 0, gate = 0, breachStart = -1, discharge = 0;
    int tick = 0;
    double gaugeA = 0, ford = 0, bypass = 0;
    Closure routes[2][2]; // profile, route
    void Open(double fraction);
    void Breach();
    bool Tick(); // one tenth of a simulated second, independent of rendering
private:
    void Measure();
};
}
