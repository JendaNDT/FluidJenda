#pragma once
#include <algorithm>
#include <cmath>

namespace Dip {
// Distance above the flat tank floor in metres. Hold the cup still at both
// endpoints with continuous velocity and acceleration.
constexpr double Side=.32, Water=.2, High=.38, Start=.3, Settle=.8;
struct Motion {
    double low=.17, travel=1.4, dwell=.6;
    double End() const { return Start+2*travel+dwell+Settle; }
    double Rim(double t) const {
        const auto ease=[](double x){
            x=std::clamp(x,0.,1.);
            return x*x*x*(10+x*(-15+6*x));
        };
        return High-(High-low)*(ease((t-Start)/travel)-ease((t-Start-travel-dwell)/travel));
    }
};
}
