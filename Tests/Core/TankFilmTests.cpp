#include "TankFilm.h"
#include <algorithm>
#include <iostream>

namespace {
using Film=Lab::TankFilm;
using Run=Lab::FilmRun;
using namespace FluidJenda;

struct MemoryFile {
    std::vector<std::uint8_t> data;
    std::int64_t cursor=0;
    bool full=false;
    std::int64_t Size() const { return std::int64_t(data.size()); }
    std::int64_t Tell() const { return cursor; }
    bool Seek(std::int64_t offset) { cursor=offset; return offset>=0 && offset<=Size(); }
    bool Read(std::uint8_t* out,std::int64_t bytes) {
        if(cursor+bytes>Size()) return false;
        std::memcpy(out,data.data()+cursor,bytes);
        cursor+=bytes;
        return true;
    }
    bool Write(const std::uint8_t* in,std::int64_t bytes) {
        if(full) return false;
        data.insert(data.end(),in,in+bytes);
        cursor+=bytes;
        return true;
    }
    bool Flush() const { return !full; }
};

bool same(const VolumeSnapshot& a,const VolumeSnapshot& b,bool event) {
    if(!a || !b || a->time!=b->time || a->events.size()!=(event?1u:0u)) return false;
    if(event && (a->events[0].id!=1 || a->events[0].time!=Run::Dt || a->events[0].region!=69)) return false;
    const auto& g=*a->Find(69);
    const auto& h=*b->Find(69);
    if(g.Config().nx!=80 || g.Config().ny!=24 || g.Config().nz!=40 ||
       g.Config().dx!=.0375 || std::abs(g.VolumeM3()-.891)>1.e-9) return false;
    for(int k=0;k<Run::Z;++k) for(int j=0;j<Run::Y;++j) for(int i=0;i<Run::X;++i) {
        auto x=*g.Cell(i,j,k),y=*h.Cell(i,j,k);
        if(x.alpha!=y.alpha || x.beta!=y.beta || x.pressurePa!=y.pressurePa ||
           x.gasPa!=y.gasPa || x.sealsAir!=y.sealsAir || x.flooded!=y.flooded) return false;
    }
    for(int d=0;d<3;++d) for(int k=0;k<Run::Z+(d==2);++k)
        for(int j=0;j<Run::Y+(d==1);++j) for(int i=0;i<Run::X+(d==0);++i) {
            auto x=*g.Face(MacAxis(d),i,j,k),y=*h.Face(MacAxis(d),i,j,k);
            if(x.speed!=y.speed || x.areaM2!=y.areaM2 || x.wallSpeed!=y.wallSpeed) return false;
        }
    return true;
}

bool legacyFilm(Film& player) {
    Lab::TankRun coarse;
    if(!coarse.Start()) return false;
    MemoryFile old;
    for(int i=0;i<2;++i) {
        if(i && !coarse.Step()) return false;
        const auto words=Lab::TankCheckpoint::Save(coarse);
        old.Write(reinterpret_cast<const std::uint8_t*>(words.data()),words.size()*8);
    }
    const std::uint64_t footer[]={0x014D4C4946393646ULL,1};
    old.Write(reinterpret_cast<const std::uint8_t*>(footer),sizeof footer);
    if(!player.Open(old) || !player.Seek(old,1) || player.Snapshot()->events.size()!=1 ||
       player.Snapshot()->Find(69)->Config().nx!=40) return false;
    const auto held=player.Snapshot();
    old.data[old.data.size()-9]=2;
    return !player.Open(old) && player.Snapshot()==held;
}
}

int main() {
    MemoryFile file;
    Run initial;
    if(!initial.Start()) return 1;
    std::vector<VolumeSnapshot> ref{initial.world.AcquireSnapshot()};
    bool valid=true;
    auto collect=[&](const Run& run) {
        ref.push_back(run.world.AcquireSnapshot());
        const auto& stats=ref.back()->Find(69)->Projection();
        valid=valid && stats.steps>=2 && stats.maxDt<=.005+1.e-12;
        return run.frame<Run::Preview;
    };
    if(Film::Record(file,100,collect)!=Film::Result::Saved || !valid) return 2;
    Film player;
    if(!player.Open(file) || player.Last()!=Run::Preview || !same(player.Snapshot(),ref[0],false)) return 3;
    auto held=player.Snapshot();
    for(int i=player.Last();i>=0;--i)
        if(!player.Seek(file,i) || !same(player.Snapshot(),ref[i],i==1)) return 4;
    for(int fps:{30,60,120}) {
        if(!player.Seek(file,0)) return 5;
        int events=0;
        for(int tick=1;player.Position()<player.Last();++tick) {
            const int frame=std::min(tick*100/fps,player.Last());
            const int previous=player.Position();
            if(!player.Seek(file,frame,true)) return 6;
            if(frame==previous) continue;
            if(!same(player.Snapshot(),ref[frame],previous==0)) return 7;
            events+=int(player.Snapshot()->events.size());
        }
        if(events!=1) return 8;
    }
    auto before=player.Snapshot();
    if(!same(held,ref[0],false) || player.Seek(file,-1) || player.Seek(file,32) ||
       player.Seek(file,1,true)) return 9;
    const int stride=Lab::FilmCheckpoint::Count*8;
    file.data[stride+123]^=1;
    if(player.Seek(file,1)) return 10;
    std::copy_n(file.data.begin()+3*stride,stride,file.data.begin()+2*stride);
    if(player.Seek(file,2)) return 11;
    file.data[100]^=1;
    if(player.Open(file)) return 12;
    file.data[100]^=1;
    file.data.pop_back();
    if(player.Open(file) || player.Snapshot()!=before || player.Position()!=31) return 13;
    MemoryFile failed;
    failed.full=true;
    if(Film::Record(failed,1,collect)!=Film::Result::FileError || player.Open(failed)) return 14;
    if(!legacyFilm(player)) return 15;
    std::cout<<"TankFilm OK\n";
}
