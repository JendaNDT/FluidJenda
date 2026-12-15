#pragma once
#include "Valley.h"
#include <cmath>

namespace Lab
{
// Consume fixed simulation ticks, independent of presentation. Limit work per
// frame and carry the unprocessed time forward instead of skipping physics.
struct ValleyClock {
    double pending=0;
    bool running=false;

    bool Frame(Valley& scene,double seconds)
    {
        if (!std::isfinite(seconds) || seconds<0) return false;
        if (!running) return true;
        pending+=seconds;
        for (int i=0;i<4 && pending>=.1-1.e-10;++i) {
            if (!scene.Tick()) return false;
            pending=std::max(0.,pending-.1);
        }
        return true;
    }
};
}
