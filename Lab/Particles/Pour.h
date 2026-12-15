#pragma once
#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace Pour {
using namespace FluidJenda;
constexpr double Rad=3.141592653589793/180.;
constexpr double Pivot=.235;
constexpr double Spacing=.01;
constexpr int Count=1000;
constexpr int Hz=600;

// Open jug, inner section 10 x 10 cm, height 13 cm. It rotates about the
// pouring edge. The receiving tank below is the floor of the closed domain.
struct Jug final : ParticleBoundary {
    double angle=0, c=1, s=0;
    explicit Jug(double deg=0):angle(deg),c(std::cos(deg*Rad)),s(std::sin(deg*Rad)) {}
    Point3 Local(Point3 p) const {
        return {p.x*c-(p.z-Pivot)*s,p.y,p.x*s+(p.z-Pivot)*c};
    }
    Point3 World(Point3 p) const {
        return {p.x*c+p.z*s,p.y,Pivot-p.x*s+p.z*c};
    }
    bool Contains(Point3 p) const {
        const auto q=Local(p);
        return q.z>=-.13 && q.z<0 && q.x>=-.10 && q.x<=0 && std::abs(q.y)<=.05;
    }
    bool Project(Point3& p,double r) const override {
        if (p.z<.08) return true;
        auto q=Local(p);
        bool moved=false;
        // Project onto the nearest face of each box expanded by the contact
        // radius. Edges are deliberately square. The lab bounds wall travel.
        auto box=[&](Point3 a,Point3 b) {
            double* axes[]={&q.x,&q.y,&q.z};
            const double lo[]={a.x-r,a.y-r,a.z-r}, hi[]={b.x+r,b.y+r,b.z+r};
            double depth=1.,target=0.;
            int axis=0;
            for (int i=0;i<3;++i) {
                const double l=*axes[i]-lo[i], h=hi[i]-*axes[i];
                if (l<=0 || h<=0) return;
                if (l<depth) { axis=i;depth=l;target=lo[i]; }
                if (h<depth) { axis=i;depth=h;target=hi[i]; }
            }
            *axes[axis]=target;
            moved=true;
        };
        box({-.108,-.058,-.138},{.008,.058,-.13});
        box({-.108,-.058,-.138},{-.1,.058,0});
        box({0,-.058,-.138},{.008,.058,0});
        box({-.108,-.058,-.138},{.008,-.05,0});
        box({-.108,.05,-.138},{.008,.058,0});
        if (moved) p=World(q);
        return true;
    }
};

struct Totals { int inside=0, between=0, below=0; };

struct Demo {
    ParticleLiquid liquid;
    Jug jug;
    int tick=0;
    bool Reset() {
        ParticleSettings settings;
        settings.spacing=Spacing;
        settings.lower={-.18,-.075,0};
        settings.upper={.24,.075,.44};
        settings.iterations=4;
        std::vector<LiquidParticle> samples;
        jug=Jug();
        for (int z=0;z<10;++z) for (int y=0;y<10;++y) for (int x=0;x<10;++x) {
            const Point3 p{(x+.5)*Spacing-.1,(y+.5)*Spacing-.05,(z+.5)*Spacing-.13};
            samples.push_back({jug.World(p),{}});
        }
        tick=0;
        return liquid.Reset(settings,std::move(samples));
    }
    bool Step(double target) {
        if (!(target>=0 && target<=120)) return false;
        const double change=std::clamp(target-jug.angle,-90./Hz,90./Hz);
        const Jug proposed(jug.angle+change);
        if (!liquid.Step(1./Hz,&proposed)) return false;
        jug=proposed;
        ++tick;
        return true;
    }
    Totals Measure() const {
        Totals t;
        for (const auto& p:liquid.Particles()) {
            if (jug.Contains(p.position)) ++t.inside;
            else if (p.position.z<.08) ++t.below;
            else ++t.between;
        }
        return t;
    }
};
}
