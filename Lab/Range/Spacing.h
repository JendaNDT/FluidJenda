#pragma once
#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <ostream>
#include <vector>

namespace RangeLab {
// Independent post-step neighbour search in the 330 x 270 x 360 mm tank.
// The 10 mm cell edge bounds the search. Per-particle display values saturate
// at that distance. Require an actual pair within range for each minimum.
struct Spacing {
    static constexpr int nx=33,ny=27,nz=36;
    std::vector<int> head,link;
    std::vector<double> nearest2;
    double minimum=0,under=0;
    int pairs8=0,pairs6=0,pairs1=0,under8=0;
    static bool below(FluidJenda::Point3 p,double gap) {
        return p.z<gap && std::abs(p.x-.165)<.075 && std::abs(p.y-.135)<.075;
    }
    bool measure(const std::vector<FluidJenda::LiquidParticle>& samples,double gap) {
        head.assign(nx*ny*nz,-1);
        link.resize(samples.size());
        nearest2.assign(samples.size(),.0001);
        double all2=.0001,gap2=.0001;
        pairs8=pairs6=pairs1=under8=0;
        for (int i=0;i<int(samples.size());++i) {
            const auto p=samples[i].position;
            if (!(p.x>=0 && p.x<.33 && p.y>=0 && p.y<.27 && p.z>=0 && p.z<.36)) return false;
            const int x=int(p.x*100),y=int(p.y*100),z=int(p.z*100);
            const bool inside=below(p,gap);
            for (int k=std::max(0,z-1);k<=std::min(nz-1,z+1);++k)
            for (int row=std::max(0,y-1);row<=std::min(ny-1,y+1);++row)
            for (int col=std::max(0,x-1);col<=std::min(nx-1,x+1);++col)
            for (int j=head[(k*ny+row)*nx+col];j>=0;j=link[j]) {
                const double r2=(p-samples[j].position).SquaredLength();
                if (r2>=.0001) continue;
                all2=std::min(all2,r2);
                nearest2[i]=std::min(nearest2[i],r2);
                nearest2[j]=std::min(nearest2[j],r2);
                const bool pairInGap=inside && below(samples[j].position,gap);
                if (pairInGap) gap2=std::min(gap2,r2);
                if (r2<.008*.008) {
                    ++pairs8;
                    if (pairInGap) ++under8;
                    if (r2<.006*.006) ++pairs6;
                    if (r2<.001*.001) ++pairs1;
                }
            }
            const int cell=(z*ny+y)*nx+x;
            link[i]=head[cell];head[cell]=i;
        }
        minimum=1000*std::sqrt(all2);
        under=1000*std::sqrt(gap2);
        return gap2<.0001;
    }
    void write(std::ostream& out) const {
        out<<','<<minimum<<','<<under<<','<<pairs8<<','<<under8<<','<<pairs6<<','<<pairs1;
    }
};
}
