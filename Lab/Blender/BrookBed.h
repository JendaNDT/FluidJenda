#pragma once
#include <algorithm>
#include <cmath>

namespace Brook {
constexpr int NX=160, NY=80, FPS=24, Last=48;
constexpr double Dx=4./NX;
constexpr double StepX=-.85, Left=.46, Right=.165;

inline double bed(double x, double y)
{
    const double edge=std::abs(y-.044*std::sin(3*x))-.61-.035*std::sin(5*x+y);
    const double bank=.64*std::pow(std::clamp(edge/.34,0.,1.),1.48);
    const double u=(x+.05+.19*y)/.402, v=(y-.07)/.32;
    const double r=std::hypot(u,v), a=std::atan2(v,u);
    const double q=r*(1.+.055*std::sin(3*a+.3)+.038*std::cos(5*a));
    const double rock=.605*std::pow(std::max(0.,1.-q*q),.43)
                    *(1.+.07*u-.045*v+.021*std::sin(x*21+y*16));
    const double ripple=.008*std::sin(7*x+5*y)*std::cos(15*y)+.005*std::sin(17*x+12*y);
    return std::max(rock,bank+.018+ripple);
}

}
