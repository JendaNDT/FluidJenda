#pragma once

#include "FluidJenda/KnownLevel.h"

namespace FluidJenda::Scenarios
{
inline KnownLevel MakeKnownLevel()
{
    // 3 x 2 cells, 0.5 m, layer 7, time 12 s, step 42.
    return {3, 2, -1.0, 2.0, 0.5, 7, 311.0, 12.0, 42,
            {310.70, 311.10, 311.00,
             310.00, 310.50, 310.95}};
}
}
