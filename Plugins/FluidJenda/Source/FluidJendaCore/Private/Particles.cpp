#include "FluidJenda/Particles.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace FluidJenda {
namespace {
bool finite3(Point3 p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

constexpr double invH2 = 1./(ParticleLiquid::Support*ParticleLiquid::Support);
constexpr double cube(double a) { return a*a*a; }
// Poly6 density in lattice units. The constant factor cancels in the constraint.
// All shells inside the support on the initially cubic lattice, including self.
constexpr double rest=1.+6*cube(1.-invH2)+12*cube(1.-2*invH2)+8*cube(1.-3*invH2);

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
    if (!finite3(s.lower) || !finite3(s.upper) || !finite3(s.gravity) ||
        !(s.spacing>=1.e-6 && s.spacing<=1.e3 && s.smoothing>=0 && s.smoothing<=1) ||
        s.iterations<1 || s.iterations>32 || particles.empty() || particles.size()>1000000)
        return false;
    const auto cells=[&](double extent){
        const double count=std::ceil(extent/(Support*s.spacing));
        return extent>=s.spacing && count>=1 && count<=1000000 ? static_cast<int>(count) : 0;
    };
    const auto box=s.upper-s.lower;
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
    next.resize(state.size());
    link.resize(state.size());
    work.resize(state.size());
    elapsed=0;
    return true;
}

bool ParticleLiquid::Constrain(Point3& centre,const ParticleBoundary* boundary) const
{
    if (!finite3(centre)) return false;
    centre=contain(centre,cfg);
    if (!boundary) return true;
    if (!boundary->Project(centre,ContactRadius()) || !finite3(centre)) return false;
    return (centre-contain(centre,cfg)).SquaredLength()==0;
}

bool ParticleLiquid::Neighbours()
{
    // One insertion per particle. Each unordered pair is encountered exactly once.
    std::fill(head.begin(),head.end(),-1);
    std::fill(work.begin(),work.end(),Work{});
    pairs.clear();
    const double scale=1./cfg.spacing;
    for (int i=0;i<static_cast<int>(next.size());++i) {
        const Point3 p=next[i].position;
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
                if (pairs.size()>=state.size()*96) return false;
                const double w=cube(u);
                const Point3 g=d*(6.*invH2*u*u);
                auto& a=work[i];
                auto& b=work[j];
                a.rho+=w; b.rho+=w;
                a.sum=a.sum+g; b.sum=b.sum-g;
                const double g2=g.SquaredLength();
                a.squared+=g2; b.squared+=g2;
                // A short-range repulsion avoids collapse at an unconfined surface.
                if (r2<.81) {
                    const auto separate=d*(.42*(.9/std::sqrt(r2)-1.));
                    a.offset=a.offset+separate; b.offset=b.offset-separate;
                }
                pairs.push_back({i,j,g,w});
            }
        }
        const int cell=(z*ny+y)*nx+x;
        link[i]=head[cell];
        head[cell]=i;
    }
    return true;
}

bool ParticleLiquid::Step(double dt,const ParticleBoundary* boundary)
{
    if (state.empty() || !(dt>0 && dt<=.1 && elapsed+dt>elapsed)) return false;
    const double d=cfg.spacing;
    for (std::size_t i=0;i<state.size();++i) {
        const auto move=(state[i].velocity+cfg.gravity*dt)*dt;
        if (!(move.SquaredLength()<=.25*d*d)) return false;
        next[i].position=state[i].position+move;
        if (!Constrain(next[i].position,boundary)) return false;
    }
    // Position Based Fluids, compression only. Jacobi relaxation solves the
    // density constraints simultaneously, not in particle traversal order.
    for (int iter=0;iter<cfg.iterations;++iter) {
        if (!Neighbours()) return false;
        for (auto& a:work)
            a.multiplier=.65*std::max(a.rho-rest,0.)/(a.sum.SquaredLength()+a.squared+.01);
        for (const auto& pair:pairs) {
            auto& a=work[pair.i];
            auto& b=work[pair.j];
            const auto corr=pair.push*(a.multiplier+b.multiplier);
            a.offset=a.offset+corr;
            b.offset=b.offset-corr;
        }
        for (std::size_t i=0;i<next.size();++i) {
            if (work[i].offset.SquaredLength()>.25) return false;
            next[i].position=next[i].position+work[i].offset*d;
            if (!Constrain(next[i].position,boundary)) return false;
        }
    }
    for (std::size_t i=0;i<next.size();++i) {
        next[i].velocity=(next[i].position-state[i].position)*(1./dt);
        if (!finite3(next[i].velocity)) return false;
        work[i].offset={};
    }
    // Symmetric XSPH using the last pressure neighbourhood. A pair exchanges
    // equal and opposite momentum even near a free surface.
    if (cfg.smoothing>0) {
        for (const auto& pair:pairs) {
            auto& a=work[pair.i];
            auto& b=work[pair.j];
            const auto dv=(next[pair.j].velocity-next[pair.i].velocity)
                           *(cfg.smoothing*pair.weight/std::max(a.rho,b.rho));
            a.offset=a.offset+dv;
            b.offset=b.offset-dv;
        }
        for (std::size_t i=0;i<next.size();++i) {
            next[i].velocity=next[i].velocity+work[i].offset;
            if (!finite3(next[i].velocity)) return false;
        }
    }
    state.swap(next);
    elapsed+=dt;
    return true;
}
}
