#pragma once
#include <algorithm>

namespace ReturnLab {
// Time relative to the common held state, in frames at 60 Hz. Both legs
// use the same smoothstep and meet with zero velocity at the extremum.
struct Excursion {
    int direction; // +1 rises first, -1 descends first, 0 stays level
    int leg=9;
    int wait=300;
    int releaseDelay() const { return 2*leg+wait; }
    double position(double frame) const {
        const double t=std::clamp(std::min(frame,2.*leg-frame)/leg,0.,1.);
        return direction*.0025*t*t*(3-2*t);
    }
    double velocity(double frame) const {
        const double t=std::clamp(std::min(frame,2.*leg-frame)/leg,0.,1.);
        return direction*.0025*6*t*(1-t)*(frame<leg?60.:-60.)/leg;
    }
};
}
