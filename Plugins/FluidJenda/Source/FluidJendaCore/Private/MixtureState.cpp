#include "FluidJenda/Mixture.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace FluidJenda {
namespace {
// FJMX 1. Fixed-width little endian words, including binary64. No padding.
// Check the entire envelope and bounded dimensions before any cell allocation.
using Word=std::uint64_t;
using Bytes=Mixture::Bytes;
constexpr Word signature=0x00000001584d4a46ULL;
constexpr std::size_t header=19;
Word sum(const Bytes& data,std::size_t count)
{
    Word h=14695981039346656037ULL;
    for (std::size_t i=0;i<count;++i) h=(h^data[i])*1099511628211ULL;
    return h;
}
struct Writer {
    Bytes b;
    void put(Word v) {
        for (int i=0;i<8;++i) b.push_back(static_cast<std::uint8_t>(v>>(8*i)));
    }
    void number(double x) {
        static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
        Word v;std::memcpy(&v,&x,8);put(v);
    }
};
struct Reader {
    const Bytes& b;
    std::size_t pos=0;
    Word get() {
        Word v=0;
        for (int i=0;i<8;++i) v|=Word(b[pos++])<<(8*i);
        return v;
    }
    double number() {
        const auto v=get();double x;std::memcpy(&x,&v,8);return x;
    }
};
}
Mixture::Bytes Mixture::Save() const
{
    if (!Valid()) return {};
    Writer w;
    w.b.reserve(8*(header+3*cells.size()+1));
    for (Word x:{signature,Word(PairProfile::Table),Word(map),Word(cfg.kind),Word(n),Word(nz),
                 Word(cells.size()),Word(tick)}) w.put(x);
    for (double v:{time,speed,residual,initialWater,initialOther,cfg.temperatureC,cfg.tension,
                   cfg.angleDeg,cfg.permeability,cfg.diffusivity,cfg.releaseRate}) w.number(v);
    for (const auto& c:cells) {w.number(c.water);w.number(c.other);w.number(c.reserve);}
    w.put(sum(w.b,w.b.size()));
    return std::move(w.b);
}
bool Mixture::Restore(const Bytes& bytes,std::uint32_t expected)
{
    if (bytes.size()<8*(header+1) || bytes.size()>8*(header+1+3*80*80*80)) return false;
    Reader tail{bytes,bytes.size()-8},r{bytes};
    if (tail.get()!=sum(bytes,bytes.size()-8) || r.get()!=signature ||
        r.get()!=PairProfile::Table || r.get()!=expected) return false;
    const auto kind=r.get(),x=r.get(),z=r.get(),count=r.get();
    if ((kind!=1 && kind!=2) || x<2 || x>80 || z<1 || z>80 || x*x*z!=count ||
        bytes.size()!=8*(header+3*count+1)) return false;
    Mixture a;
    a.cfg.kind=PairKind(kind);a.n=int(x);a.nz=int(z);a.map=expected;a.tick=r.get();
    for (double* p:{&a.time,&a.speed,&a.residual,&a.initialWater,&a.initialOther,
                    &a.cfg.temperatureC,&a.cfg.tension,&a.cfg.angleDeg,&a.cfg.permeability,
                    &a.cfg.diffusivity,&a.cfg.releaseRate}) *p=r.number();
    a.cells.resize(count);
    for (auto& c:a.cells) c={r.number(),r.number(),r.number()};
    if (r.pos!=bytes.size()-8 || !a.Valid()) return false;
    *this=std::move(a);return true;
}

bool Mixture::Expand(const LayerGrid& grid)
{
    const int side=grid.side;
    if (side<2 || side>80 || grid.columns.size()!=std::size_t(side*side)) return false;
    Mixture a;
    a.cfg=grid.profile;a.n=side;a.nz=a.cfg.kind==PairKind::Oil?side*7/10:side;
    a.map=grid.map;a.time=grid.time;a.tick=grid.tick;
    const int plane=side*side;
    a.cells.resize(plane*a.nz);
    const double d=.1/side;
    const double water=FluidMaterial::Water().MassKg(d*d*d);
    const double oil=FluidMaterial::Oil().MassKg(d*d*d);
    for (int i=0;i<plane;++i) {
        const auto& col=grid.columns[i];
        const auto& m=col.mass;
        if (!(col.momentum.SquaredLength()==0 && m.water>=0 && m.other>=0 && m.reserve==0 &&
              std::isfinite(m.water+m.other))) return false;
        a.initialWater+=m.water;a.initialOther+=m.other;
        if (a.cfg.kind==PairKind::Oil && std::abs(m.water/water+m.other/oil-a.nz)>1.e-10) return false;
        for (int z=0;z<a.nz;++z) {
            auto& c=a.cells[i+plane*z];
            if (a.cfg.kind==PairKind::Oil) {
                double f=std::clamp(m.water/water-z,0.,1.);
                if (f<1.e-13) f=0;
                if (f>1-1.e-13) f=1;
                c={water*f,oil*(1-f),0};
            } else c={m.water/a.nz,m.other/a.nz,0};
        }
    }
    if (!a.Valid()) return false;
    *this=std::move(a);return true;
}
MixStatus Mixture::Collapse(LayerGrid& out) const
{
    if (!Valid()) return MixStatus::Invalid;
    if (speed!=0) return MixStatus::Moving;
    if (ThinLayer()) return MixStatus::ThinLayer;
    const int plane=n*n;
    LayerGrid trial{cfg,n,map,tick,time,{}};
    trial.columns.resize(plane);
    for (int i=0;i<plane*nz;++i) {
        auto& m=trial.columns[i%plane].mass;
        if (cells[i].reserve!=0) return MixStatus::Unresolved;
        m.water+=cells[i].water;m.other+=cells[i].other;
    }
    // Prove representability in every voxel before replacing the output.
    Mixture back;
    if (!back.Expand(trial)) return MixStatus::Unresolved;
    for (std::size_t i=0;i<cells.size();++i) {
        const auto& c=cells[i];const auto& d=back.cells[i];
        if (std::abs(c.water-d.water)+std::abs(c.other-d.other)>1.e-11*(c.water+c.other))
            return MixStatus::Unresolved;
    }
    out=std::move(trial);
    return MixStatus::Ok;
}
}
