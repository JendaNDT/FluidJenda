#pragma once
#include "../Gap/Block.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>

namespace GravityLab {
using namespace Basin;
constexpr int count=13122, side=15, passes=4;
constexpr double dt=1./480, scale=.001/dt; // one millilitre per particle
using Totals=std::array<double,4>;
inline Totals read(const ParticleLiquid& water) {
    return {water.BoundaryImpulse().z,water.BoundaryDensityImpulse().z,
            water.UpwardImpulse(),water.UpwardDensityImpulse()};
}
inline bool close(double a,double b) { return std::abs(a-b)<1.e-11; }

struct Face {
    double sum=0;
    std::array<double,side*side> bins{};
    void add(Point3 p,double impulse) {
        const auto cell=[](double x) {
            return std::clamp(int(std::floor(100*x)),0,side-1);
        };
        sum+=impulse;
        bins[cell(p.x-.09)+side*cell(p.y-.06)]+=impulse;
    }
};

// The initial prediction and each Jacobi pass project all particles once.
// Record only the vertical component of contact. Density support is measured separately
// by ParticleLiquid. Fold the rounded edges into the outermost 10 mm cells.
struct Recorder final : ParticleBoundary {
    Block block;
    int supportPercent=50;
    mutable int calls=0;
    mutable std::array<Face,2> faces{};
    mutable std::array<Face,2> prediction{};
    WallSample SupportAt(Point3 p,double d) const override {
        // Block uses HalfKernel. Scale both terms relative to its 50%,
        // leaving projection and the tank's mirror walls unchanged.
        if (!supportPercent) return {};
        auto sample=block.SupportAt(p,d);
        const double ratio=supportPercent/50.;
        sample.density*=ratio;
        sample.push=sample.push*ratio;
        return sample;
    }
    bool Project(Point3& p,double r) const override {
        const auto before=p;
        if (!block.Project(p,r)) return false;
        const double z=(before.z-p.z)*scale;
        if (z!=0) {
            const int face=z>0?0:1;
            // Round trips through local coordinates can move a side contact by a few ulps.
            if (std::abs(z)>1.e-12 && (face==0)!=(before.z<block.mid)) return false;
            faces[face].add(before,std::abs(z));
        }
        if (++calls==count) prediction=faces;
        return true;
    }
};

struct HeldBlockState {
    int radius,stage;
    double gap,time;
    std::vector<LiquidParticle> samples=std::vector<LiquidParticle>(count);
    Totals reference;
    bool load(const char* path,bool quick) {
        std::ifstream in(path);
        if (!(in>>radius>>stage>>gap>>time) || (radius!=38 && radius!=48) ||
            (stage!=4 && stage!=10) || (quick && stage!=4) ||
            !close(gap,quick?.05:.0475) ||
            !close(time,(quick?1:stage*36+9+300+318)/60.)) return false;
        for (auto& a:samples) {
            auto& p=a.position;
            auto& v=a.velocity;
            if (!(in>>p.x>>p.y>>p.z>>v.x>>v.y>>v.z)) return false;
        }
        for (double& value:reference) if (!(in>>value)) return false;
        std::string extra;
        return !(in>>extra);
    }
};
}
