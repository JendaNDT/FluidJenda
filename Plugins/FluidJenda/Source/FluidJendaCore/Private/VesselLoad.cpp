#include "FluidJenda/VesselLoad.h"
#include <cmath>
#include <utility>

namespace FluidJenda {
bool VesselLoad::Begin(const FloatingVessel& body,const ParticleLiquid& water)
{
    if (!(body.Inertia()>0)) return false;
    original.clear();
    original.reserve(water.Particles().size());
    for (const auto& a:water.Particles())
        original.push_back(body.Boundary().Contains(a.position));
    material=water.Material();
    spacing=water.Spacing();
    time=water.Time();
    if (!Sample(body,water)) return false;
    initial=reading.inside;
    return true;
}

bool VesselLoad::Sample(const FloatingVessel& body,const ParticleLiquid& water)
{
    if (water.Material()!=material || !(body.Inertia()>0 && spacing==water.Spacing() && time<=water.Time()) ||
        original.size()!=water.Particles().size()) return false;
    const auto& g=body.Geometry();
    const double half=.5*g.width+g.wall;
    std::size_t retained=0,above=0,away=0,external=0;
    const auto centre=body.Read().centre;
    Point3 sum;
    for (std::size_t i=0;i<original.size();++i) {
        const auto p=water.Particles()[i].position;
        if (body.Boundary().Contains(p)) {
            if (original[i]) ++retained;
            else ++external;
            sum=sum+(p-centre);
        } else if (original[i]) {
            const auto q=body.Boundary().Local(p);
            if (q.z>=0 && std::abs(q.x)<=half && std::abs(q.y)<=half) ++above;
            else ++away;
        }
    }
    const double volume=spacing*spacing*spacing;
    const auto count=retained+external;
    reading.inside=count*volume;
    reading.originalInside=retained*volume;
    reading.originalAbove=above*volume;
    reading.originalAway=away*volume;
    reading.fromOutside=external*volume;
    reading.massKg=g.dryMass+material.MassKg(reading.inside);
    reading.waterCentre=count?centre+sum*(1./count):centre;
    reading.combinedCentre=centre+sum*(material.MassKg(volume)/reading.massKg);
    time=water.Time();
    return true;
}

bool VesselLoad::MakeFill(const FloatingVessel& body,ParticleSettings settings,
                          int layers,int steps,double dt,std::vector<LiquidParticle>& result)
{
    const auto& g=body.Geometry();
    const double d=settings.spacing;
    if (!(body.Inertia()>0 && d>0 && settings.gravity.x==0 && settings.gravity.y==0 &&
          layers>=0 && steps>=0 && dt>0 && dt<=.01 && layers*d<=g.depth+1.e-12)) return false;
    if (!layers) {result.clear();return true;}
    const double side=std::round(g.width/d);
    if (!(side>=1 && side*side*layers<=1000000 && std::abs(g.width/d-side)<1.e-8)) return false;
    const int n=static_cast<int>(side);
    const double pad=4*d,half=.5*g.width+g.wall+pad;
    settings.lower={};
    settings.upper={2*half,2*half,g.Height()+2*pad};
    OpenVessel upright;
    if (!upright.Set(g,{half,half,g.Height()+pad},0,OpenVessel::Rim::Flush)) return false;
    std::vector<LiquidParticle> samples;
    samples.reserve(n*n*layers);
    for (int k=0;k<layers;++k)
    for (int j=0;j<n;++j)
    for (int i=0;i<n;++i) {
        const Point3 p{(i+.5-.5*n)*d,(j+.5-.5*n)*d,(k+.5)*d-g.depth};
        samples.push_back({upright.World(p),{}});
    }
    ParticleLiquid prep;
    if (!prep.Reset(settings,std::move(samples))) return false;
    for (int i=0;i<steps;++i) if (!prep.Step(dt,&upright)) return false;
    samples.clear();
    samples.reserve(prep.Particles().size());
    const auto& r=body.Read();
    for (const auto& a:prep.Particles()) {
        if (!upright.Contains(a.position)) return false;
        const auto p=body.Boundary().World(upright.Local(a.position));
        const auto arm=p-r.centre;
        samples.push_back({p,{r.speed*arm.z,0,r.velocity-r.speed*arm.x}});
    }
    result=std::move(samples);
    return true;
}
}
