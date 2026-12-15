#pragma once
#include "Valley.h"
#include <cmath>

namespace Wave
{
// Copy a suffix of the parent map (including the dam) to a 2x finer
// field. The cut is in whole world metres. No interpolated terrain.
inline bool refineFrom(const FluidJenda::Flow& coarse,FluidJenda::Flow& field,int start)
{
    if (coarse.dx!=.25 || field.dx!=.125 || start<0 || start>=coarse.section/4 ||
        field.nx!=2*(coarse.nx-start*4) || field.ny!=2*coarse.ny ||
        coarse.time!=0 || field.time!=0) return false;
    field.section=2*(coarse.section-start*4);
    field.openEast=coarse.openEast;
    field.downstreamLevel=coarse.downstreamLevel;
    field.dry=coarse.dry;
    field.roughness=coarse.roughness;
    const FluidJenda::Cell empty;
    for (int j=0;j<field.ny;++j) for (int i=0;i<field.nx;++i) {
        auto& cell=field.cells[j*field.nx+i];
        cell=coarse.cells[(j/2)*coarse.nx+start*4+i/2];
        // Edges belong only on the boundary of the parent footprint.
        if (i%2==0) cell.east=empty.east;
        if (j%2==0) cell.north=empty.north;
    }
    return true;
}

inline void fineBreach(FluidJenda::Flow& coarse,FluidJenda::Flow& field)
{
    Lab::ApplyBreach(coarse,field.time);
    for (int j=0;j<field.ny;++j)
        field.cells[j*field.nx+field.section-1].east=
            coarse.cells[(j/2)*coarse.nx+coarse.section-1].east;
}

// No interface or imposed hydrograph. The 25 cm scene supplies only the
// initial geometry, water and breach law. Only the fine field is stepped.
struct UniformValley {
    Lab::Valley parent{4};
    FluidJenda::Flow field{Lab::Valley::Width*8,Lab::Valley::Height*8,.125};

    UniformValley() { refineFrom(parent.field,field,0); }
    void updateBreach() { fineBreach(parent.field,field); }
};
}
