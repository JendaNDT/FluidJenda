#include "Valley.h"
#include <cmath>
#include <cstring>
#include <limits>

namespace Lab
{
namespace
{
// Little-endian uint32 and IEEE binary64, independent of pointers and struct layout.
using Bytes=std::vector<std::uint8_t>;
using Word=std::uint32_t;
constexpr Word Magic=0x53564a46, Version=1, MapRevision=1;
static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);

Word checksum(const Bytes& data, std::size_t end)
{
    Word hash=2166136261u;
    for (std::size_t i=0;i<end;++i) hash=(hash^data[i])*16777619u;
    return hash;
}
struct Writer {
    Bytes bytes;
    void put(Word v) {
        for (int i=0;i<4;++i) bytes.push_back(static_cast<std::uint8_t>(v>>(8*i)));
    }
    void number(double x) {
        std::uint64_t bits;
        std::memcpy(&bits,&x,8);
        put(static_cast<Word>(bits));
        put(static_cast<Word>(bits>>32));
    }
};
struct Reader {
    const Bytes& data;
    std::size_t pos=0;
    bool ok=true;
    Word word() {
        if (data.size()-pos<4) { ok=false; return 0; }
        Word value=0;
        for (int i=0;i<4;++i) value|=static_cast<Word>(data[pos++])<<(8*i);
        return value;
    }
    int integer(int max) {
        const auto v=word();
        if (v>static_cast<Word>(max)) { ok=false; return 0; }
        return static_cast<int>(v);
    }
    double number(double low, double high) {
        std::uint64_t bits=word();
        bits|=static_cast<std::uint64_t>(word())<<32;
        double x;
        std::memcpy(&x,&bits,8);
        if (!std::isfinite(x) || x<low || x>high) { ok=false; return 0; }
        return x;
    }
};
}

std::vector<std::uint8_t> Valley::Encode() const
{
    Writer w;
    w.bytes.reserve(256+field.cells.size()*24);
    w.put(Magic); w.put(Version); w.put(MapRevision); w.put(static_cast<Word>(field.nx/Width));
    w.put(tick); w.put(closeAt); w.put(roadCm+30); w.put(culvert);
    w.number(gate); w.number(target); w.number(breachStart); w.number(discharge);
    w.number(pipeFlow); w.number(pipeVolume);
    w.number(field.crossed); w.number(field.added); w.number(field.lost);
    w.put(static_cast<Word>(field.steps)); w.put(static_cast<Word>(field.retries));
    for (const auto& pair:routes) for (const auto& r:pair) {
        w.put(r.closed); w.number(r.clearFrom);
    }
    w.put(drive.phase); w.put(drive.route); w.put(drive.profile); w.put(drive.wheel);
    w.number(drive.y); w.number(drive.peak); w.number(drive.peakTime);
    for (const auto& c:field.cells) {
        w.number(c.water.h); w.number(c.water.qx); w.number(c.water.qy);
    }
    w.put(checksum(w.bytes,w.bytes.size()));
    return std::move(w.bytes);
}

std::unique_ptr<Valley> Valley::Decode(const Bytes& bytes,int maxResolution)
{
    if (bytes.size()<16 || bytes.size()>MaxBytes) return {};
    Reader tail{bytes,bytes.size()-4};
    if (tail.word()!=checksum(bytes,bytes.size()-4)) return {};
    Reader r{bytes};
    if (r.word()!=Magic || r.word()!=Version || r.word()!=MapRevision) return {};
    const int resolution=r.integer(MaxResolution);
    if (!Supports(resolution) || resolution>maxResolution) return {};
    auto result=std::make_unique<Valley>(resolution);
    auto& v=*result;
    auto& f=v.field;
    v.tick=r.integer(100000000);
    f.time=.1*v.tick;
    v.closeAt=r.integer(v.tick+200);
    const int cm=r.integer(150)-30;
    if (!v.SetRoad(cm,r.integer(1)!=0)) return {};
    v.gate=r.number(0,1); v.target=r.number(0,1);
    v.breachStart=r.number(-1,f.time);
    if (v.breachStart!=-1 && (v.breachStart<0 || v.gate || v.target || v.closeAt)) return {};
    if (v.closeAt && (v.closeAt<=v.tick || v.gate!=1 || v.target!=1)) return {};
    v.discharge=r.number(-1e5,1e5);
    v.pipeFlow=r.number(-1e5,1e5); v.pipeVolume=r.number(-1e8,1e8);
    f.crossed=r.number(-1e8,1e8); f.added=r.number(0,0); f.lost=r.number(0,v.initial+1e-6);
    f.steps=r.word(); f.retries=r.word();
    if (f.steps<static_cast<std::size_t>(v.tick) || f.steps>2000000000 || f.retries>2000000000) return {};
    f.evaluations=f.steps+f.retries;
    for (auto& pair:v.routes) for (auto& route:pair) {
        route.closed=r.integer(1)!=0;
        route.clearFrom=r.number(-1,f.time);
        if (route.clearFrom!=-1 && (!route.closed || route.clearFrom<0 || f.time-route.clearFrom>=2)) return {};
    }
    auto& d=v.drive;
    d.phase=static_cast<Drive::Phase>(r.integer(Drive::Stopped));
    d.route=r.integer(1); d.profile=r.integer(1); d.wheel=r.integer(3);
    d.y=r.number(8,56); d.peak=r.number(0,100); d.peakTime=r.number(0,f.time);
    if ((d.phase==Drive::Arrived && d.y<56) || (d.phase==Drive::Moving && d.y==56) ||
        (d.phase==Drive::Stopped)!=(d.peak>=(d.profile?.30:.20))) return {};
    if (!r.ok || bytes.size()!=r.pos+24*f.cells.size()+4) return {};
    for (auto& c:f.cells) {
        auto& w=c.water;
        w.h=r.number(0,100);
        w.qx=r.number(-100*w.h,100*w.h);
        w.qy=r.number(-100*w.h,100*w.h);
        if (!c.Valid()) return {};
    }
    if (!r.ok || std::abs(f.Volume()+f.lost-v.initial)>1.e-6) return {};
    v.UpdateBreach();
    v.Measure();
    return result;
}
}
