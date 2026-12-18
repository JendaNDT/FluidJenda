#pragma once
#include "FluidJenda/SurfaceExchange.h"
#include "../Particles/Pour.h"
#include <algorithm>
#include <cmath>

namespace Carry {
using namespace FluidJenda;
constexpr int Hz=600, Columns=19, Rows=4, Divider=8;
constexpr double Dx=.05, Start=.25, Middle=.1, LeftDepth=.14, RightDepth=.035;
constexpr double CellArea=Dx*Dx;

// A prescribed hand motion in world coordinates. Reuse the same wall
// constraints as the local jug test, translated with the pouring lip.
struct Cup final : ParticleBoundary {
    Pour::Jug local;
    Point3 lip;
    Cup(Point3 position={},double degrees=0):local(degrees),lip(position) {}
    Point3 Shift() const { return lip-Point3{0,0,Pour::Pivot}; }
    bool Contains(Point3 p) const { return local.Contains(p-Shift()); }
    bool Project(Point3& p,double r) const override {
        const auto shift=Shift();
        auto q=p-shift;
        const auto before=q;
        if (!local.Project(q,r)) return false;
        if ((q-before).SquaredLength()>0) p=q+shift;
        return true;
    }
};

struct Totals {
    double left=0,right=0,inCup=0,air=0;
    double Total() const { return left+right+inCup+air; }
};

inline double ease(double t) {
    t=std::clamp(t,0.,1.);
    return t*t*(3.-2.*t);
}

struct Demo {
    explicit Demo(FluidMaterial material={}):grid(Columns,Rows,Dx,material) {}
    Flow grid;
    ParticleLiquid liquid;
    SurfaceExchange transfer;
    Cup cup;
    int tick=0,layers=0;
    double initial=0,loaded=0,dropped=0;
    Point3 taken{},landed{};
    double maxVolumeError=0,maxImpulseError=0;
    double destination=.69;
    double Time() const { return double(tick)/Hz; }
    double StartZ() const { return LeftDepth+.13-layers*Pour::Spacing; }
    bool Reset(int depth,double targetX=.69) {
        if (depth<1 || depth>7 || !(targetX>=.65 && targetX<=.75)) return false;
        destination=targetX;
        tick=0;
        layers=depth;
        loaded=dropped=maxVolumeError=maxImpulseError=0;
        taken=landed={};
        grid.time=grid.added=grid.lost=grid.lastDt=0;
        grid.steps=grid.evaluations=grid.retries=0;
        for (int j=0;j<Rows;++j) for (int i=0;i<Columns;++i) {
            Cell c;
            if (i==Divider) c.solid=true;
            else if (i<Divider) c.water={LeftDepth,.04*LeftDepth,0};
            else c.water.h=RightDepth;
            grid.cells[j*Columns+i]=c;
        }
        initial=grid.Volume();
        cup=Cup({Start,Middle,StartZ()});
        ParticleSettings settings;
        settings.material=grid.Material();
        settings.spacing=Pour::Spacing;
        settings.lower={0,0,-.02};
        settings.upper={Columns*Dx,Rows*Dx,.55};
        return liquid.Prepare(settings);
    }
    Point3 Momentum() const {
        Point3 sum{};
        for (const auto& c:grid.cells)
            sum=sum+Point3{c.water.qx,c.water.qy,0}*(grid.Material().DensityKgM3()*CellArea);
        const double d=liquid.Spacing();
        const double mass=liquid.Material().MassKg(d*d*d);
        for (const auto& p:liquid.Particles()) sum=sum+p.velocity*mass;
        return sum;
    }
    // Only measure discontinuities at conversion. Gravity, hand motion,
    // bed and walls deliver external impulses during the solver steps.
    void Audit(Point3 before,double supportZ) {
        const Point3 delta=Momentum()+Point3{0,0,supportZ}-before;
        maxImpulseError=std::max(maxImpulseError,std::sqrt(delta.SquaredLength()));
    }
    bool Scoop() {
        if (!layers || tick || loaded) return false;
        std::vector<Point3> sites;
        for (int z=0;z<layers;++z) for (int y=0;y<10;++y) for (int x=0;x<10;++x)
            sites.push_back({Start-.10+(x+.5)*.01,Middle-.05+(y+.5)*.01,StartZ()-.13+(z+.5)*.01});
        ExchangeReceipt batch;
        const auto before=Momentum();
        if (!transfer.Take(grid,liquid,sites,batch)) return false;
        taken=batch.momentum;
        loaded=batch.volume;
        Audit(before,0);
        return true;
    }
    bool Step(double target) {
        if (!loaded || !(target>=0 && target<=120) || tick>=10000000) return false;
        const double time=double(tick+1)/Hz;
        const double change=std::clamp((time<=2?0.:target)-cup.local.angle,-90./Hz,90./Hz);
        const Cup proposed({Start+(destination-Start)*ease((time-.6)/1.35),Middle,
                            StartZ()+(.32-StartZ())*ease(time/.6)},cup.local.angle+change);
        if (!liquid.Step(1./Hz,&proposed) || !grid.Advance(time)) return false;
        ++tick;
        cup=proposed;
        std::vector<std::size_t> hits;
        for (std::size_t i=0;i<liquid.Particles().size();++i) {
            const auto& p=liquid.Particles()[i].position;
            if (cup.Contains(p)) continue;
            std::size_t cell;
            double surface;
            if (!transfer.Column(grid,p,cell,surface) || p.z>surface+liquid.ContactRadius()) continue;
            hits.push_back(i);
        }
        if (!hits.empty()) {
            const auto before=Momentum();
            ExchangeReceipt batch;
            if (!transfer.Land(grid,liquid,hits,batch)) return false;
            dropped+=batch.volume;
            landed=landed+batch.momentum;
            Audit(before,batch.momentum.z);
        }
        maxVolumeError=std::max(maxVolumeError,std::abs(grid.Volume()+liquid.Volume()-initial));
        return true;
    }
    Totals Measure() const {
        Totals t;
        for (std::size_t i=0;i<grid.cells.size();++i) {
            const auto amount=grid.cells[i].water.h*CellArea;
            if (i%Columns<Divider) t.left+=amount;
            else t.right+=amount;
        }
        for (const auto& p:liquid.Particles())
            (cup.Contains(p.position)?t.inCup:t.air)+=.000001;
        return t;
    }
};
}
