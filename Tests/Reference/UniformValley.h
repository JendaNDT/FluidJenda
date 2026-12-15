#pragma once
#include "Valley.h"
#include <cmath>

namespace Wave
{
// No interface or imposed hydrograph. The 25 cm scene supplies only the
// initial geometry, water and breach law. Only the fine field is stepped.
struct UniformValley {
    Lab::Valley parent{4};
    FluidJenda::Flow field{Lab::Valley::Width*8,Lab::Valley::Height*8,.125};

    UniformValley()
    {
        const auto& coarse=parent.field;
        field.section=2*coarse.section;
        field.openEast=coarse.openEast;
        field.downstreamLevel=coarse.downstreamLevel;
        field.dry=coarse.dry;
        field.roughness=coarse.roughness;
        const FluidJenda::Cell empty;
        for (int j=0;j<field.ny;++j) for (int i=0;i<field.nx;++i) {
            auto& cell=field.cells[j*field.nx+i];
            cell=coarse.cells[(j/2)*coarse.nx+i/2];
            // Edges belong only on the boundary of the parent footprint.
            if (i%2==0) cell.east=empty.east;
            if (j%2==0) cell.north=empty.north;
        }
    }

    void updateBreach()
    {
        auto& coarse=parent.field;
        Lab::ApplyBreach(coarse,field.time);
        for (int j=0;j<field.ny;++j)
            field.cells[j*field.nx+field.section-1].east=
                coarse.cells[(j/2)*coarse.nx+coarse.section-1].east;
    }
};
}
