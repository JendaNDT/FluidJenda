#pragma once
#include "FluidJenda/Immersion.h"
#include <cmath>

namespace FluidJenda {
// Subtract the open cavity from the homogeneous outer prism. Axis depth
// and centre depth are measured down from the centre of the opening.
struct VesselMass {
    double depth=0,outer=0,inner=0;
    bool Measure(const VesselGeometry& g)
    {
        outer=g.Area()*g.Height();
        inner=g.Capacity();
        if (!(outer>inner && g.dryMass>0 && std::isfinite(g.dryMass))) return false;
        depth=.5*(outer*g.Height()-inner*g.depth)/(outer-inner);
        return depth>0 && depth<g.Height();
    }
    double SpecificInertia(const VesselGeometry& g,double axis) const
    {
        const auto specific=[&](double width,double height) {
            const double arm=.5*height-axis;
            return (width*width+height*height)/12.+arm*arm;
        };
        return (outer*specific(g.width+2*g.wall,g.Height())-
                inner*specific(g.width,g.depth))/(outer-inner);
    }
};
}
