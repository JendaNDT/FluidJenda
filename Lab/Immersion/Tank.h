#pragma once
#include "Motion.h"
#include "FluidJenda/Immersion.h"

namespace Dip {
using namespace FluidJenda;
constexpr int Hz=600,Cells=4;
constexpr double Dx=Side/Cells;

struct Tank {
    Flow grid{Cells,Cells,Dx};
    Immersion body;
    double initial=0,maxError=0;
    int tick=0;
    bool Reset(VesselGeometry shape={},double load=0) {
        for (auto& cell:grid.cells) { cell={};cell.water.h=Water; }
        grid.time=grid.lastDt=grid.added=grid.lost=0;
        grid.steps=grid.evaluations=grid.retries=0;
        body=Immersion{};
        tick=0;
        initial=grid.Volume()+load;
        maxError=0;
        return body.Attach(grid,Cells/2,Cells/2,shape,High-shape.Height(),load);
    }
    bool Next(double rim,bool free=false) {
        if (!grid.Advance(double(tick+1)/Hz)) return false;
        if (!(free?body.Release(grid):body.Hold(grid,rim-body.Geometry().Height()))) return false;
        ++tick;
        maxError=std::max(maxError,std::abs(grid.Volume()+body.Read().inside-initial));
        return maxError<1.e-12;
    }
    double Stage(int i) const {
        const auto& c=grid.cells[i];
        return c.bed+c.water.h;
    }
    double MeanStage() const {
        double sum=0;
        for (int i=0;i<Cells*Cells;++i) sum+=Stage(i);
        return sum/(Cells*Cells);
    }
};
}
