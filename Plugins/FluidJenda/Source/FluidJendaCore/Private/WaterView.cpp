#include "FluidJenda/WaterView.h"
#include "FluidJenda/SurfaceExchange.h"
#include <cmath>

namespace FluidJenda {
namespace {
struct PreparedView {
    const WaterView& view;
    SurfaceKind kind;
    const SurfaceWaves* field;
    bool coupled;
    PreparedView(const WaterView& v,SurfaceKind k)
        :view(v),kind(k),field(v.tank?&v.tank->Waves():v.waves),
         coupled(k==SurfaceKind::WithWaves && field && field->Ready() &&
                 (v.tank || (v.grid && SurfaceExchange::Classify(*v.grid,*field)==PoolStatus::Coupled))) {}

    SurfaceReading read(const WaterQuery& q) const {
        SurfaceReading r;
        r.region=view.region;r.layer=view.layer;r.revision=view.revision;
        if ((view.grid!=nullptr)==(view.tank!=nullptr) || (view.tank && view.waves) ||
            !std::isfinite(view.origin.SquaredLength()) ||
            (kind!=SurfaceKind::Base && kind!=SurfaceKind::WithWaves)) return r;
        const double x=q.X-view.origin.x,y=q.Y-view.origin.y;
        FluidMaterial fluid;
        if (view.grid) {
            const auto& g=*view.grid;
            const auto sample=SampleFlow(g,q,view.layer,view.origin.x,view.origin.y);
            if (sample.Status==WaterStatus::Invalid || sample.TimeSeconds<0) return r;
            r.status=sample.Status;r.time=sample.TimeSeconds;r.age=q.TimeSeconds-r.time;
            if (!sample.Reading) return r;
            const auto& d=*sample.Reading;
            r.bed=view.origin.z+g.cells[std::size_t(y/g.dx)*g.nx+std::size_t(x/g.dx)].bed;
            r.depth=d.Depth;
            r.hasCurrent=d.Surface.has_value();
            r.current={d.VelocityX,d.VelocityY,0};
            fluid=g.Material();
        } else {
            if (!field->Ready() || !std::isfinite(x+y+q.TimeSeconds+q.MaxAgeSeconds) ||
                q.TimeSeconds<field->Time() || q.MaxAgeSeconds<0) return r;
            const auto& p=field->Pool();
            r.time=field->Time();r.age=q.TimeSeconds-r.time;
            if (q.Layer!=view.layer || x<0 || y<0 || x>=p.length || y>=p.width) {
                r.status=WaterStatus::Outside;return r;
            }
            if (r.age>q.MaxAgeSeconds) {r.status=WaterStatus::Stale;return r;}
            r.status=WaterStatus::Wet;r.bed=view.origin.z;r.depth=view.tank->Read().level;
            fluid=p.fluid;
        }
        r.hasColumn=true;
        r.materialId=fluid.Id();r.density=fluid.DensityKgM3();r.viscosity=fluid.DynamicViscosityPaS();
        if (r.status==WaterStatus::Dry) return r;
        r.hasSurface=true;
        r.base=r.bed+r.depth;
        WaveSample s;
        const auto invalid=[&]() {
            SurfaceReading missing;
            missing.region=r.region;missing.layer=r.layer;missing.revision=r.revision;
            missing.time=r.time;missing.age=r.age;return missing;
        };
        if (kind==SurfaceKind::WithWaves) {
            if (!coupled || !field->Sample(x,y,s)) return invalid();
            r.hasWaves=true;r.elevation=s.elevation;r.verticalSpeed=s.verticalSpeed;
        }
        r.normal=Point3{-s.slopeX,-s.slopeY,1}*(1./std::hypot(s.slopeX,s.slopeY,1.));
        r.depth+=r.elevation;
        r.height=r.base+r.elevation;
        r.bottomPressure=fluid.HydrostaticPressurePa(r.depth);
        if (!(r.depth>0 && std::isfinite(r.height+r.bottomPressure+r.verticalSpeed+
                                          r.normal.SquaredLength()))) return invalid();
        return r;
    }
};
}
SurfaceReading ProbeWater(const WaterView& v,const WaterQuery& q,SurfaceKind k)
{
    return PreparedView(v,k).read(q);
}
std::vector<SurfaceReading> ProbeWaterBatch(const WaterView& v,const std::vector<WaterQuery>& queries,SurfaceKind k)
{
    PreparedView prepared(v,k);
    std::vector<SurfaceReading> out;
    out.reserve(queries.size());
    for (const auto& q:queries) out.push_back(prepared.read(q));
    return out;
}
}
