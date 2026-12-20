#pragma once
#include "TankRun.h"
#include <cstring>

namespace Lab {
// Tank69 v1 (hra) a v2 (film). Little endian words, IEEE doubles. Gate and
// one-shot event cursor are uniquely determined by the accepted frame.
template<class R,std::uint64_t Magic>
class TankArchive final : private FluidJenda::VolumeSeed {
    using Word=std::uint64_t;
    static constexpr int N=R::X*R::Y*R::Z;
    static constexpr int Faces=3*N+R::X*R::Y+R::X*R::Z+R::Y*R::Z;
    const Word* data;
    explicit TankArchive(const Word* p):data(p){}
    static Word Bits(double d) { Word w; std::memcpy(&w,&d,8); return w; }
    static double Real(Word w) { double d; std::memcpy(&d,&w,8); return d; }
    static Word Check(const Word* p) {
        Word h=14695981039346656037ULL;
        for(int i=0;i<Count-1;++i) h=(h^p[i])*1099511628211ULL;
        return h;
    }
    FluidJenda::VolumeCell Cell(int i,int j,int k,FluidJenda::VolumeCell c) const override {
        const Word* p=data+2+4*((k*R::Y+j)*R::X+i);
        c.beta=R::Solid(i,j,k) ? 0 : 1;
        c.alpha=Real(p[0]); c.pressurePa=Real(p[1]); c.gasPa=Real(p[2]);
        // Původní záznamy obsahovaly pouze příznak uzavření kapsy.
        c.sealsAir=(p[3]&1)!=0;
        c.flooded=(p[3]&2)!=0;
        return c;
    }
    FluidJenda::VolumeFace Face(FluidJenda::MacAxis a,int i,int j,int k,FluidJenda::VolumeFace f) const override {
        const int axis=int(a);
        if (!axis && i==R::Gate && (!data[1] || k>=R::Sill+R::Lift)) f.areaM2=0;
        const int base=axis*N+(axis>0?R::Y*R::Z:0)+(axis>1?R::X*R::Z:0);
        f.speed=Real(data[2+4*N+base+(k*(R::Y+(axis==1))+j)*(R::X+(axis==0))+i]);
        return f;
    }
public:
    static constexpr int Count=3+4*N+Faces;
    static std::vector<Word> Save(const R& run) {
        auto state=run.world.AcquireSnapshot();
        auto& grid=*state->Find(69);
        std::vector<Word> v{Magic,Word(run.frame)};
        v.reserve(Count);
        for(int k=0;k<R::Z;++k) for(int j=0;j<R::Y;++j) for(int i=0;i<R::X;++i) {
            auto& c=*grid.Cell(i,j,k);
            const Word flags=Word(c.sealsAir)|(Word(c.flooded)<<1);
            v.insert(v.end(),{Bits(c.alpha),Bits(c.pressurePa),Bits(c.gasPa),flags});
        }
        for(int a=0;a<3;++a) for(int k=0;k<R::Z+(a==2);++k)
            for(int j=0;j<R::Y+(a==1);++j) for(int i=0;i<R::X+(a==0);++i)
                v.push_back(Bits(grid.Face(FluidJenda::MacAxis(a),i,j,k)->speed));
        v.push_back(Check(v.data()));
        return v;
    }
    static bool Load(R& run,const std::vector<Word>& v) {
        if(v.size()!=Count || v[0]!=Magic || v[1]>2147483646 || v.back()!=Check(v.data())) return false;
        for(int i=0;i<N;++i) if(v[5+4*i]>3) return false;
        TankArchive seed(v.data());
        return bool(run.Start(&seed,int(v[1]))); // transactional Prepare
    }
};
using TankCheckpoint=TankArchive<TankRun,0x014B4E4154393646ULL>;
using FilmCheckpoint=TankArchive<FilmRun,0x024B4E4154393646ULL>;
}
