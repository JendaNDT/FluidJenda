#pragma once
#include "FluidJenda/Thermal.h"

namespace ThermalLab {
using namespace FluidJenda;
enum Experiment { Equal, Winter, Melt, Closed, Open, Boil, Count };
inline constexpr const char* names[]={"equal","winter","melt","closed","open","boil"};
inline HeatSetup setup(int experiment)
{
    HeatSetup s;
    s.waterKg=.1;
    if (experiment==Equal) {
        s.waterK=283.15;s.bodyK=303.15;s.bodyCapacity=418;s.conductance=35;
    } else if (experiment==Winter) s.waterK=278.15;
    else if (experiment==Melt) {s.waterK=273.15;s.iceFraction=1;}
    else if (experiment==Boil) s.waterK=373.15;
    else {s.waterKg=.3;s.waterK=333.15;}
    return s;
}
inline HeatInput drive(int experiment,int step,int hz)
{
    HeatInput u;
    if (experiment==Winter) {
        const double power=.1*(5*WaterHeat::LiquidCp+WaterHeat::Fusion+5*WaterHeat::IceCp)/30;
        if (step<30*hz) u.ambientW=-power;
        else u.heaterW=power;
    } else if (experiment==Melt) u.heaterW=.1*WaterHeat::Fusion/60;
    else if (experiment==Closed || experiment==Open) {
        if (step%(6*hz)<3*hz) u.evaporationM3s=.001;
        u.mixingM3s=.0015;
        u.condensationM3s=.002;
        if (experiment==Open) u.ventM3s=.001;
    } else if (experiment==Boil) {u.heaterW=25;u.mixingM3s=.0015;}
    return u;
}
}
