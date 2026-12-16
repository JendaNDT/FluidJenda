#include "FluidJenda/OpenVessel.h"
#include <cmath>
#include <iomanip>
#include <iostream>

using namespace FluidJenda;
int main()
{
    const VesselGeometry g{.12,.075,.015,.015,1.6};
    constexpr double tankArea=.33*.27;
    double base,angle,outside,far;
    std::cout<<std::setprecision(14);
    while (std::cin>>base>>angle>>outside>>far) {
        OpenVessel cup;
        const double z=base*.001+g.Height()*std::cos(angle);
        if (!cup.Set(g,{.165,.135,z},angle) || !(outside>0 && outside<12000) ||
            !std::isfinite(base+angle+outside+far)) return 2;
        // Flat equivalent surface for the exterior water, excluding every
        // particle currently in the cavity. Pitch is held at the sampled pose.
        double lo=0,hi=.36;
        for (int j=0;j<52;++j) {
            const double level=.5*(lo+hi);
            if (tankArea*level-cup.EnvelopeBelow(level)<outside*1.e-6) lo=level;
            else hi=level;
        }
        const double h=.5*(lo+hi),d=cup.EnvelopeBelow(h);
        std::cout<<1000*h<<' '<<1.e6*d<<' '<<1.e6*(d-cup.VolumeBelow(h))<<' '
                 <<1.e6*cup.EnvelopeBelow(far*.001)<<'\n';
    }
    return std::cin.eof() && std::cout?0:3;
}
