#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace FluidJenda {
namespace {
Point3 cross(Point3 a,Point3 b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
bool finite3(Point3 p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

constexpr double invH2 = 1./(ParticleLiquid::Support*ParticleLiquid::Support);
constexpr double cube(double a) { return a*a*a; }
// Poly6 density in lattice units. The constant factor cancels in the constraint.
// All shells inside the support on the initially cubic lattice, including self.
constexpr double rest=1.+6*cube(1.-invH2)+12*cube(1.-2*invH2)+8*cube(1.-3*invH2);

// Reflection in marked axes of a polar vector, followed by negation.
Point3 oppositeImage(Point3 g,int axes)
{
    return {(axes&1)?g.x:-g.x,(axes&2)?g.y:-g.y,(axes&4)?g.z:-g.z};
}

Point3 contain(Point3 p,const ParticleSettings& c)
{
    const double r=.48*c.spacing;
    return {std::clamp(p.x,c.lower.x+r,c.upper.x-r),
            std::clamp(p.y,c.lower.y+r,c.upper.y-r),
            std::clamp(p.z,c.lower.z+r,c.upper.z-r)};
}
}

bool ParticleLiquid::Reset(const ParticleSettings& s, std::vector<LiquidParticle> particles)
{
    return !particles.empty() && Configure(s,std::move(particles));
}

bool ParticleLiquid::Prepare(const ParticleSettings& s)
{
    return Configure(s,{});
}

bool ParticleLiquid::Inject(LiquidParticle particle,const ParticleBoundary* wall)
{
    if (!nx || state.size()>=1000000 || !finite3(particle.velocity)) return false;
    auto p=particle.position;
    if (!Constrain(p,wall) || (p-particle.position).SquaredLength()>1.e-24) return false;
    const double gap=.96*cfg.spacing;
    for (const auto& a:state) if ((p-a.position).SquaredLength()<gap*gap) return false;
    state.push_back(particle);
    ResizeWork();
    return true;
}

bool ParticleLiquid::Configure(const ParticleSettings& s,std::vector<LiquidParticle> particles)
{
    if (!s.capillarity.Valid() || !finite3(s.lower) || !finite3(s.upper) || !finite3(s.gravity) ||
        !(s.spacing>=1.e-6 && s.spacing<=1.e3 && s.smoothing>=0 && s.smoothing<=1) ||
        !(s.smoothingHz>=0 && std::isfinite(s.smoothingHz)) ||
        !(s.contactRadius>0 && s.contactRadius<=.5) ||
        !s.separation.Valid() || s.iterations<1 || s.iterations>32 || particles.size()>1000000)
        return false;
    const auto cells=[&](double extent){
        const double count=std::ceil(extent/(Support*s.spacing));
        return extent>=s.spacing && count>=1 && count<=1000000 ? static_cast<int>(count) : 0;
    };
    const auto box=s.upper-s.lower;
    // With at least one support radius between opposite planes, only
    // the nearer image can be in range on each axis.
    if (s.mirrorWalls && std::min({box.x,box.y,box.z})<Support*s.spacing) return false;
    const int a=cells(box.x), b=cells(box.y), c=cells(box.z);
    const auto size=static_cast<long long>(a)*b*c;
    if (size<1 || size>8000000) return false;
    for (const auto& p:particles) {
        if (!finite3(p.position) || !finite3(p.velocity) ||
            (p.position-contain(p.position,s)).SquaredLength()>0) return false;
    }
    cfg=s;
    nx=a; ny=b; nz=c;
    head.resize(static_cast<std::size_t>(size));
    state=std::move(particles);
    ResizeWork();
    elapsed=0;
    upward=upwardDensity=0;
    impulse=angularImpulse=densityImpulse={};
    return true;
}

void ParticleLiquid::ResizeWork()
{
    next.resize(state.size());
    link.resize(state.size());
    work.resize(state.size());
}

bool ParticleLiquid::Constrain(Point3& centre,const ParticleBoundary* boundary) const
{
    if (!finite3(centre)) return false;
    centre=contain(centre,cfg);
    if (!boundary) return true;
    if (!boundary->Project(centre,ContactRadius()) || !finite3(centre)) return false;
    return (centre-contain(centre,cfg)).SquaredLength()==0;
}

// Images supply the density missing behind a wall. A mirrored neighbour
// is never closer than the real neighbour, so we reuse the real pair list.
// Images are constraints only and have no mass, momentum or XSPH samples.
bool ParticleLiquid::AddImages(int i,int j,Point3 d,Point3 lo,Point3 hi)
{
    const double x=std::abs(lo.x)<std::abs(hi.x)?lo.x:hi.x;
    const double y=std::abs(lo.y)<std::abs(hi.y)?lo.y:hi.y;
    const double z=std::abs(lo.z)<std::abs(hi.z)?lo.z:hi.z;
    const int mask=(std::abs(x)<Support?1:0)|(std::abs(y)<Support?2:0)|(std::abs(z)<Support?4:0);
    // Include all relevant combinations for edges and corners.
    for (int axes=mask;axes;axes=(axes-1)&mask) {
        const Point3 delta{(axes&1)?x:d.x,(axes&2)?y:d.y,(axes&4)?z:d.z};
        const double t=1.-delta.SquaredLength()*invH2;
        if (t<=0.) continue;
        if (images.size()>=next.size()*96) return false;
        const Point3 g=delta*(6.*invH2*t*t);
        work[i].rho+=cube(t);
        work[i].sum=work[i].sum+g;
        if (i==j) {
            // Moving a particle by dx moves its own image by -dx.
            work[i].sum=work[i].sum+g;
        } else {
            work[j].rho+=cube(t);
            work[j].sum=work[j].sum+oppositeImage(g,axes);
            work[i].squared+=g.SquaredLength();
            work[j].squared+=g.SquaredLength();
        }
        images.push_back({i,j,g,axes});
    }
    return true;
}

bool ParticleLiquid::Neighbours()
{
    // One insertion per particle. Each unordered pair is encountered exactly once.
    std::fill(head.begin(),head.end(),-1);
    std::fill(work.begin(),work.end(),Work{});
    pairs.clear();
    images.clear();
    const double scale=1./cfg.spacing;
    const auto rule=cfg.separation;
    const double cutoff=rule.strength>0 ? rule.distance*rule.distance : 0.;
    for (int i=0;i<static_cast<int>(next.size());++i) {
        const Point3 p=next[i].position;
        if (cfg.mirrorWalls && !AddImages(i,i,{},(p-cfg.lower)*(scale*2),(p-cfg.upper)*(scale*2)))
            return false;
        const Point3 grid=(p-cfg.lower)*(scale/Support);
        const int x=std::min(static_cast<int>(grid.x),nx-1);
        const int y=std::min(static_cast<int>(grid.y),ny-1);
        const int z=std::min(static_cast<int>(grid.z),nz-1);
        for (int k=std::max(0,z-1);k<=std::min(z+1,nz-1);++k)
        for (int row=std::max(0,y-1);row<=std::min(y+1,ny-1);++row)
        for (int col=std::max(0,x-1);col<=std::min(x+1,nx-1);++col) {
            for (int j=head[(k*ny+row)*nx+col];j>=0;j=link[j]) {
                const Point3 d=(p-next[j].position)*scale;
                const double r2=d.SquaredLength();
                const double u=1.-r2*invH2;
                if (u<=0) continue;
                // Coincident samples have no well-defined separation direction.
                if (r2<1.e-16) return false;
                // Refuse collapsed clouds before quadratic storage can exhaust memory.
                if (pairs.size()>=next.size()*96) return false;
                const double w=cube(u);
                const Point3 g=d*(6.*invH2*u*u);
                auto& a=work[i];
                auto& b=work[j];
                a.rho+=w; b.rho+=w;
                a.sum=a.sum+g; b.sum=b.sum-g;
                const double g2=g.SquaredLength();
                a.squared+=g2; b.squared+=g2;
                // A short-range repulsion avoids collapse at an unconfined surface.
                if (r2<cutoff) {
                    const auto separate=d*(rule.strength*(rule.distance/std::sqrt(r2)-1.));
                    a.offset=a.offset+separate; b.offset=b.offset-separate;
                }
                pairs.push_back({i,j,g,w});
                if (cfg.mirrorWalls) {
                    const auto sum=p+next[j].position;
                    if (!AddImages(i,j,d,(sum-cfg.lower*2)*scale,(sum-cfg.upper*2)*scale))
                        return false;
                }
            }
        }
        const int cell=(z*ny+y)*nx+x;
        link[i]=head[cell];
        head[cell]=i;
    }
    return true;
}

Point3 ParticleLiquid::BoundaryAngularImpulse(Point3 reference) const
{
    return angularImpulse+cross(cfg.lower-reference,impulse);
}

bool ParticleLiquid::Step(double dt,const ParticleBoundary* boundary)
{
    if (nx==0 || !(dt>0 && dt<=.1 && elapsed+dt>elapsed)) return false;
    if (state.empty()) {
        impulse=angularImpulse=densityImpulse={};
        upward=upwardDensity=0;
        elapsed+=dt;
        return true;
    }
    const double d=cfg.spacing;
    const bool capillary=cfg.capillarity.tensionNm>0;
    if (capillary && !CapillaryKick(dt)) return false;
    if (boundary) wallPush.resize(state.size());
    Point3 reaction,moment,density;
    double positive=0, positiveDensity=0;
    const auto apply=[&](Point3 position,Point3 correction) {
        reaction=reaction+correction;
        positive+=std::max(0.,correction.z);
        moment=moment+cross(position-cfg.lower,correction);
    };
    const auto project=[&](Point3& p){
        if (!boundary) return Constrain(p,nullptr);
        const auto start=contain(p,cfg);
        if (!Constrain(p,boundary)) return false;
        apply(start,start-p);
        return true;
    };
    for (std::size_t i=0;i<state.size();++i) {
        auto velocity=state[i].velocity+cfg.gravity*dt;
        if (capillary) velocity=velocity+work[i].sum;
        const auto move=velocity*dt;
        if (!(move.SquaredLength()<=.25*d*d)) return false;
        next[i].position=state[i].position+move;
        if (!project(next[i].position)) return false;
    }
    // Position Based Fluids, compression only. Jacobi relaxation solves the
    // density constraints simultaneously, not in particle traversal order.
    for (int iter=0;iter<cfg.iterations;++iter) {
        if (!Neighbours()) return false;
        if (boundary) {
            for (std::size_t i=0;i<work.size();++i) {
                const auto sample=boundary->SupportAt(next[i].position,d);
                if (!(sample.density>=0 && std::isfinite(sample.density)) ||
                    !std::isfinite(sample.push.SquaredLength())) return false;
                work[i].rho+=sample.density;
                work[i].sum=work[i].sum+sample.push;
                wallPush[i]=sample.push;
            }
        }
        for (auto& a:work)
            a.multiplier=.65*std::max(a.rho-rest,0.)/(a.sum.SquaredLength()+a.squared+.01);
        for (const auto& pair:pairs) {
            auto& a=work[pair.i];
            auto& b=work[pair.j];
            const auto corr=pair.push*(a.multiplier+b.multiplier);
            a.offset=a.offset+corr;
            b.offset=b.offset-corr;
        }
        for (const auto& image:images) {
            auto& a=work[image.i];
            auto& b=work[image.j];
            const auto corr=image.push*(a.multiplier+b.multiplier);
            a.offset=a.offset+corr;
            if (image.i!=image.j) b.offset=b.offset+oppositeImage(corr,image.axes);
        }
        for (std::size_t i=0;i<next.size();++i) {
            if (boundary) {
                const Point3 delta=wallPush[i]*work[i].multiplier;
                work[i].offset=work[i].offset+delta;
                density=density+delta*(-d);
                positiveDensity+=std::max(0.,delta.z*(-d));
                apply(next[i].position,delta*(-d));
            }
            if (work[i].offset.SquaredLength()>.25) return false;
            next[i].position=next[i].position+work[i].offset*d;
            if (!project(next[i].position)) return false;
        }
    }
    for (std::size_t i=0;i<next.size();++i) {
        next[i].velocity=(next[i].position-state[i].position)*(1./dt);
        if (!finite3(next[i].velocity)) return false;
        work[i].offset={};
    }
    // Symmetric XSPH using the last pressure neighbourhood. A pair exchanges
    // equal and opposite momentum even near a free surface.
    if (cfg.physicalViscosity) {
        if (!Diffuse(dt,boundary,reaction,moment,positive)) return false;
    } else if (cfg.smoothing>0) {
        // Preserve the decay of a unit relaxation mode under substepping.
        // Changes to pair weights and pressure still depend on the step.
        const double ratio=cfg.smoothingHz*dt;
        const double smoothing=(cfg.smoothingHz==0 || ratio==1 || cfg.smoothing==1)
            ?cfg.smoothing:-std::expm1(ratio*std::log1p(-cfg.smoothing));
        for (const auto& pair:pairs) {
            auto& a=work[pair.i];
            auto& b=work[pair.j];
            const auto dv=(next[pair.j].velocity-next[pair.i].velocity)
                           *(smoothing*pair.weight/std::max(a.rho,b.rho));
            a.offset=a.offset+dv;
            b.offset=b.offset-dv;
        }
        for (std::size_t i=0;i<next.size();++i) {
            next[i].velocity=next[i].velocity+work[i].offset;
            if (!finite3(next[i].velocity)) return false;
        }
    }
    const double scale=cfg.material.DensityKgM3()*d*d*d/dt;
    const auto result=reaction*scale;
    const auto rotation=moment*scale;
    const auto support=density*scale;
    if (!finite3(result) || !finite3(rotation) || !finite3(support)) return false;
    if (!std::isfinite(positive*scale) || !std::isfinite(positiveDensity*scale)) return false;
    upward=positive*scale;
    upwardDensity=positiveDensity*scale;
    densityImpulse=support;
    impulse=result;
    angularImpulse=rotation;
    state.swap(next);
    elapsed+=dt;
    return true;
}
}
