#include "Sediment.h"
#include <iostream>
#include <cstdlib>

namespace {
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << why << '\n'; std::exit(1);}
}
double experiment(double rate,int hz)
{
    FluidJenda::Flow column(1,1,1);
    auto& cells=column.cells;
    cells[0].bed=.1;
    cells[0].water.h=.5;
    Lab::Sediment s{160};
    for (int i=0;i<600*hz;++i) {
        require(s.Step(column,0,rate,.005,.01,1./hz),"advance sediment");
        require(column.Volume()==.5 && std::abs(s.Total()-160)<1.e-8 && cells[0].bed>=0,"independent budgets");
    }
    const double change=.1-cells[0].bed;
    std::cout << rate << ',' << hz << ',' << change << ',' << s.exportedKg << '\n';
    cells[0].water.h=0;
    require(s.Step(column,0,0,0,0,1) && s.suspendedKg==0 && std::abs(s.Total()-160)<1.e-8,"dry deposit");
    return change;
}
}
int main()
{
    // Preset numerical tolerance: one tenth of a millimetre when halving dt.
    constexpr double tolerance=.0001;
    for (double rate:{.12,.012,0.}) {
        const double a=experiment(rate,2),b=experiment(rate,4);
        require(std::abs(a-b)<tolerance && (rate>0?a>0:a==0),"step sensitivity");
    }
    FluidJenda::Flow column(1,1,1);
    column.cells[0].bed=.001;
    column.cells[0].water.h=1;
    Lab::Sediment s{1.6};
    require(s.Step(column,0,100,0,2,1) && column.cells[0].bed==0 && s.exportedKg==1.6,"hard floor");
    require(!s.Step(column,0,-1,0,0,1) && s.exportedKg==1.6,"invalid forcing");
}
