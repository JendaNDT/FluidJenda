#include "FluidJenda/Immersion.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace FluidJenda {
namespace {
constexpr double Gravity=9.81;
bool usable(const Cell& c)
{
    const auto& w=c.water;
    return !c.solid && std::isfinite(c.bed) && w.h>=0 && std::isfinite(w.h) &&
        std::isfinite(w.qx) && std::isfinite(w.qy) && (w.h>0 || (w.qx==0 && w.qy==0));
}
bool finiteReading(const VesselReading& r)
{
    for (double n:{r.time,r.bottom,r.velocity,r.inside,r.inflow,r.displaced,r.mass,r.weight,
                   r.buoyancy,r.drag,r.grip,r.support,r.rimHead,r.impulseX,r.impulseY})
        if (!std::isfinite(n)) return false;
    return true;
}
}

bool Immersion::Attach(const Flow& grid,int x,int y,const VesselGeometry& g,
                       double bottom,double initialWater)
{
    if (dx!=0 || x<1 || y<1 || x>=grid.nx || y>=grid.ny ||
        grid.cells.size()!=static_cast<std::size_t>(grid.nx)*grid.ny ||
        !(grid.dx>0 && std::isfinite(grid.dx)) || !(grid.time>=0 && std::isfinite(grid.time)) ||
        !(g.width>0 && g.depth>0 && g.wall>0 && g.base>0 && g.dryMass>0 &&
          g.discharge>0 && g.discharge<=1 && g.drag>=0 && std::isfinite(g.drag)) ||
        !(initialWater>=0 && initialWater<=g.Capacity()) || !std::isfinite(g.Capacity()) ||
        !std::isfinite(bottom+g.Height()) || !(g.Area()>0 && g.Area()<=3.2*grid.dx*grid.dx) ||
        !std::isfinite(g.Area()) || !std::isfinite(grid.dx*grid.dx)) return false;
    std::array<Patch,4> footprint{};
    for (int k=0;k<4;++k) {
        const auto i=static_cast<std::size_t>(y-1+k/2)*grid.nx+(x-1+k%2);
        const auto& cell=grid.cells[i];
        if (!usable(cell) || bottom<cell.bed+cell.water.h) return false;
        footprint[k]={i,cell.bed,cell.bed};
    }
    VesselReading start;
    start.time=grid.time;
    start.bottom=bottom;
    start.inside=initialWater;
    start.mass=g.dryMass+grid.Material().MassKg(initialWater);
    start.weight=start.grip=start.mass*Gravity;
    if (!finiteReading(start)) return false;
    patches=footprint;
    shape=g;
    material=grid.Material();
    current=start;
    dx=grid.dx;nx=grid.nx;ny=grid.ny;
    return true;
}

bool Immersion::Evaluate(const Flow& grid,double bottom,Trial& trial) const
{
    trial={};
    auto& r=trial.body;
    r.time=grid.time;
    const double dt=r.time-current.time;
    r.bottom=bottom;
    r.velocity=(bottom-current.bottom)/dt;
    const double area=dx*dx, fraction=shape.Area()/(4*area);
    const double height=shape.Height();
    // h stores actual exterior volume per plan area. Invert
    // h = stage - base - fraction * submergedHeight(stage).
    const auto submerged=[&](double h,double base){
        return std::clamp((base+h-bottom)/(1.-fraction),0.,height);
    };
    std::array<double,4> request{};
    double total=0;
    for (int k=0;k<4;++k) {
        const auto& patch=patches[k];
        const auto water=grid.cells[patch.index].water;
        const double stage=patch.base+water.h+fraction*submerged(water.h,patch.base);
        const double head=std::max(0.,stage-(bottom+height));
        // Each quadrant supplies one quarter of the inner perimeter.
        // Do not drain below the lip, even on a large step.
        const double rate=(2./3.)*shape.discharge*shape.width*std::sqrt(2.*Gravity*head)*head;
        request[k]=std::min({rate*dt,head*area,water.h*area});
        if (!std::isfinite(stage) || !std::isfinite(request[k])) return false;
        total+=request[k];
        r.rimHead=std::max(r.rimHead,head);
    }
    const double intake=std::min(total,shape.Capacity()-current.inside);
    const double scale=total>0?intake/total:0;
    r.inside=std::min(shape.Capacity(),current.inside+intake);
    r.inflow=intake/dt;
    double removed=0;
    for (int k=0;k<4;++k) {
        const auto& patch=patches[k];
        auto& water=trial.water[k];
        const auto old=grid.cells[patch.index].water;
        water=old;
        const double volume=scale*request[k];
        if (volume>0) {
            water.h=old.h-volume/area;
            if (!(water.h>=0 && old.h>0)) return false;
            water.qx*=water.h/old.h;
            water.qy*=water.h/old.h;
            removed+=(old.h-water.h)*area;
            r.impulseX+=material.DensityKgM3()*area*(old.qx-water.qx);
            r.impulseY+=material.DensityKgM3()*area*(old.qy-water.qy);
        }
        // Increasing this effective bed drives neighbouring faces in Flow.
        // No water is added to simulate displacement.
        const double rise=fraction*submerged(water.h,patch.base);
        trial.beds[k]=patch.base+rise;
        if (!std::isfinite(trial.beds[k])) return false;
        r.displaced+=rise*area;
    }
    if (std::abs(removed-(r.inside-current.inside))>1.e-12*shape.Capacity()) return false;
    r.mass=shape.dryMass+material.MassKg(r.inside);
    r.weight=r.mass*Gravity;
    r.buoyancy=material.SpecificWeightNPerM3(Gravity)*r.displaced;
    const double wet=std::min(1.,r.displaced/(shape.Area()*shape.base));
    r.drag=-.5*material.DensityKgM3()*shape.drag*shape.Area()*wet*r.velocity*std::abs(r.velocity);
    // Incoming water has zero vertical momentum in the depth-averaged grid.
    // Difference the combined momentum so the newly entrained mass counts once.
    r.grip=(r.mass*r.velocity-current.mass*current.velocity)/dt+r.weight-r.buoyancy-r.drag;
    return finiteReading(r);
}

bool Immersion::Advance(Flow& grid,double bottom,bool free)
{
    const double dt=grid.time-current.time;
    if (grid.Material()!=material || dx==0 || grid.dx!=dx || grid.nx!=nx || grid.ny!=ny ||
        grid.cells.size()!=static_cast<std::size_t>(nx)*ny || !std::isfinite(bottom) ||
        !(dt>=1.e-7 && dt<=.01+1.e-12)) return false;
    double floor=patches[0].base;
    for (const auto& patch:patches) {
        const auto& cell=grid.cells[patch.index];
        if (!usable(cell) || cell.bed!=patch.bed) return false;
        floor=std::max(floor,patch.base);
    }
    Trial trial;
    if (!free) {
        if (bottom<floor || !Evaluate(grid,bottom,trial)) return false;
    } else {
        // Implicit vertical balance, with a unilateral floor reaction.
        double low=floor;
        if (!Evaluate(grid,low,trial)) return false;
        if (trial.body.grip>=0) {
            trial.body.support=trial.body.grip;
        } else {
            const double speed=std::max(0.,current.velocity);
            const double accel=material.SpecificWeightNPerM3(Gravity)*shape.Area()*shape.Height()/shape.dryMass;
            double high=current.bottom+dt*(speed+dt*accel)+1.e-6;
            if (!Evaluate(grid,high,trial) || trial.body.grip<0) return false;
            for (int k=0;k<54;++k) {
                const double mid=low+(high-low)*.5;
                if (!Evaluate(grid,mid,trial)) return false;
                if (trial.body.grip>0) high=mid;
                else low=mid;
            }
            if (std::abs(trial.body.grip)>1.e-6*(1.+trial.body.weight)) return false;
        }
        trial.body.grip=0;
    }
    for (int k=0;k<4;++k) {
        auto& c=grid.cells[patches[k].index];
        c.water=trial.water[k];
        c.bed=patches[k].bed=trial.beds[k];
    }
    current=trial.body;
    return true;
}
bool Immersion::Hold(Flow& grid,double bottom) { return Advance(grid,bottom,false); }
bool Immersion::Release(Flow& grid) { return Advance(grid,0.,true); }

double Immersion::Admit(double volume)
{
    if (!dx || !(volume>0 && std::isfinite(volume))) return 0;
    const double inside=std::min(shape.Capacity(),current.inside+volume);
    const double accepted=inside-current.inside;
    const double mass=shape.dryMass+material.MassKg(inside);
    if (!(accepted>0 && std::isfinite(mass*Gravity))) return 0;
    current.velocity*=current.mass/mass;
    current.inside=inside;
    current.mass=mass;
    current.weight=mass*Gravity;
    return accepted;
}

bool Immersion::ToParticles(const Flow& grid,ParticleLiquid& target,ParticleSettings settings)
{
    if (grid.Material()!=material || settings.material!=material ||
        (target.nx && target.Material()!=material)) return false;
    if (!dx || grid.dx!=dx || grid.nx!=nx || grid.ny!=ny || grid.time!=current.time ||
        grid.cells.size()!=static_cast<std::size_t>(nx)*ny || !target.state.empty() ||
        !(current.inside>0 && current.displaced==0 && std::abs(current.velocity)<1.e-8) ||
        !(settings.spacing>=1.e-6 && std::isfinite(settings.spacing))) return false;
    for (const auto& patch:patches) {
        const auto& c=grid.cells[patch.index];
        if (!usable(c) || c.bed!=patch.base || c.bed+c.water.h>current.bottom) return false;
    }
    const double n=std::ceil(shape.width/settings.spacing-1.e-10);
    const double levels=std::ceil(shape.depth/settings.spacing-1.e-10);
    const double slots=n*n*levels;
    if (!(n>=1 && levels>=1 && slots<=1000000)) return false;
    const int side=static_cast<int>(n);
    const int count=static_cast<int>(std::max(1.,std::ceil(slots*(current.inside/shape.Capacity())-1.e-10)));
    settings.spacing=std::cbrt(current.inside/count);
    const double pitch=shape.width/n, vertical=shape.depth/levels;
    if (std::min(pitch,vertical)<.96*settings.spacing) return false;
    const double x0=(patches[0].index%nx+1)*dx-shape.width*.5;
    const double y0=(patches[0].index/nx+1)*dx-shape.width*.5;
    std::vector<LiquidParticle> samples;
    samples.reserve(count);
    for (int i=0;i<count;++i) {
        Point3 p{x0+(i%side+.5)*pitch,y0+(i/side%side+.5)*pitch,
                 current.bottom+shape.base+(i/(side*side)+.5)*vertical};
        samples.push_back({p,{0,0,current.velocity}});
    }
    if (!target.Reset(settings,std::move(samples))) return false;
    target.elapsed=current.time;
    current.inside=current.inflow=current.impulseX=current.impulseY=0;
    current.mass=shape.dryMass;
    current.grip=current.weight=shape.dryMass*Gravity;
    return true;
}
}
