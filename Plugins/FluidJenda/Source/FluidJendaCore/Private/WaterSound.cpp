#include "FluidJenda/WaterSound.h"
#include "FluidJenda/Region.h"
#include "FluidJenda/Thermal.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

namespace FluidJenda {
namespace {
bool point(Point3 p) {return p.SquaredLength()<1.e20;}
double unit(double x) {return std::clamp(x,0.,1.);}
bool contact(SoundKind k) {return k==SoundKind::Drop || k==SoundKind::Foot;}
bool valid(const SoundInput& s)
{
    if (!point(s.position) || !s.id || s.kind>SoundKind::Boil || s.material<=0) return false;
    for (double v:{s.impulseNs,s.depthM,s.speedMps,s.flowM3s,s.slope,s.fallM,s.watts})
        if (!(v>=0 && v<1.e9)) return false;
    for (double v:{s.turbulence,s.airFraction,s.fill,s.occlusion})
        if (!(v>=0 && v<=1)) return false;
    return true;
}
auto identity(const SoundInput& a)
{
    return std::make_tuple(a.region,a.layer,a.kind,a.id);
}
auto order(const SoundInput& a)
{
    return std::make_tuple(a.position.x,a.position.y,a.position.z,a.layer,a.kind,a.region,a.id);
}
double strength(const SoundInput& s)
{
    switch (s.kind) {
    case SoundKind::Drop: return unit(std::sqrt(s.impulseNs/.002));
    case SoundKind::Foot: return unit(std::sqrt(unit(s.depthM/.06))*s.speedMps/1.5);
    case SoundKind::Brook: return unit(std::sqrt(s.flowM3s/.03)*(.25+2*s.slope+.65*s.turbulence));
    case SoundKind::Fall: return unit(std::sqrt(s.flowM3s*9810*s.fallM/1200)*(.55+.6*s.airFraction));
    case SoundKind::Pour: return unit(std::sqrt(s.flowM3s/.0003)*(.6+.4*unit(s.fallM/.2)));
    case SoundKind::Boil: return unit(std::sqrt(s.watts/50));
    }
    return 0;
}
double tone(const SoundInput& s)
{
    const double scale=s.material==3?.42:s.material==2?.72:1.;
    if (s.kind==SoundKind::Pour) return scale*(.75+.75*s.fill);
    if (s.kind==SoundKind::Drop) return scale*(1.4-.55*unit(s.impulseNs/.002));
    if (s.kind==SoundKind::Fall) return scale*(1.2-.5*unit(s.fallM/4));
    return scale;
}
}

SoundListener Listen(const WaterView& v,Point3 p,std::uint32_t layer,double t,double age,SurfaceKind mode)
{
    SoundListener l;
    l.position=p;l.layer=layer;
    const auto r=ProbeWater(v,{p.x,p.y,layer,t,age},mode);
    if (r.status==WaterStatus::Wet && r.hasSurface && p.z>=r.bed) {
        l.validWater=true;l.material=r.materialId;l.immersionM=r.height-p.z;
    }
    return l;
}
void CollectImpacts(const Region& r,SoundFrame& f)
{
    if (!r.grid || r.tick!=f.tick) return;
    for (const auto& e:r.lastEvents) if (e.tick==r.tick && e.pressure>0) {
        SoundInput a;
        a.eventTick=e.tick;a.id=e.id;a.region=r.id;a.layer=r.layer;a.position=r.origin+e.position;
        a.material=r.grid->Material().Id();a.impulseNs=e.pressure;
        f.inputs.push_back(a);
    }
}
void CollectHeat(const ThermalChamber& c,std::uint32_t region,std::uint32_t layer,Point3 p,SoundFrame& f)
{
    if (c.Tick()!=f.tick || !(f.dt>0)) return;
    for (const auto& e:c.Events()) if (e.tick==f.tick) {
        SoundInput a;
        a.region=region;a.layer=layer;a.position=p;
        if (e.kind==HeatEventKind::Boil) {
            a.kind=SoundKind::Boil;a.id=1;a.watts=e.kg*WaterHeat::Vaporization/f.dt;
        } else if (e.kind==HeatEventKind::Drip) {
            a.eventTick=e.tick;a.id=e.id;a.impulseNs=e.impulseNs;
        } else continue;
        f.inputs.push_back(a);
    }
}
bool BrookAt(const WaterView& v,Point3 p,double width,double grade,double previous,
             std::uint64_t id,SoundFrame& f)
{
    const auto r=ProbeWater(v,{p.x,p.y,v.layer,f.time,f.dt});
    if (r.status!=WaterStatus::Wet || !r.hasCurrent || !(width>0 && previous>=0)) return false;
    SoundInput a;
    a.kind=SoundKind::Brook;a.id=id;a.position={p.x,p.y,r.height};a.region=v.region;
    a.layer=v.layer;a.material=r.materialId;a.depthM=r.depth;a.speedMps=std::sqrt(r.current.SquaredLength());
    a.flowM3s=a.depthM*a.speedMps*width;a.slope=grade;
    a.turbulence=unit(std::abs(a.speedMps-previous)/std::max(.01,a.speedMps));
    if (!valid(a)) return false;
    f.inputs.push_back(a);
    return true;
}

bool WaterSound::Configure(const SoundConfig& c)
{
    if (c.voices>32 || !(c.clusterM>=.01 && c.clusterM<=10 && c.off>0 && c.off<c.on &&
        c.on<=1 && c.fadeS>=.005 && c.fadeS<=1)) return false;
    for (auto s:c.sound)
        if (!(s.gain>=0 && s.gain<=4 && s.pitch>=.25 && s.pitch<=3 && s.brightness>=.1 &&
              s.brightness<=3 && s.priority>=0 && s.priority<=10)) return false;
    config=c;Clear();return true;
}
void WaterSound::Clear()
{
    voices.clear();generators.clear();report={};
    world=0;tick=0;serial=0;time=0;fraction=0;samples=0;
}
bool WaterSound::Submit(const SoundFrame& f,bool restored)
{
    const auto& l=f.listener;
    const bool reset=restored || f.world!=world;
    if (!f.world || !(f.dt>=1./Rate && f.dt<=.25 && f.time>=0 && std::isfinite(f.time)) ||
        (!reset && (f.tick<=tick || f.time<=time)) || !point(l.position) || !point(l.right) ||
        !std::isfinite(l.immersionM) || f.inputs.size()>65536 ||
        !std::all_of(f.inputs.begin(),f.inputs.end(),valid)) return false;
    if (reset) Clear();
    world=f.world;tick=f.tick;time=f.time;
    const double exact=f.dt*Rate+fraction;
    samples=unsigned(std::floor(exact+1.e-9));fraction=exact-samples;
    const bool submerged=l.validWater && l.immersionM>(report.submerged?-.015:.015);
    const double target=submerged?.68+.32*unit(l.immersionM/.15):0;
    const double wet=target+(report.underwater-target)*std::exp(-f.dt/.065);
    report={};report.submerged=submerged;report.underwater=wet;

    // Canonical simultaneous input order, independent of producer ordering.
    auto inputs=f.inputs;
    std::stable_sort(inputs.begin(),inputs.end(),[](const auto& a,const auto& b){return order(a)<order(b);});
    std::set<decltype(identity(SoundInput{}))> seen;
    using Tile=std::tuple<unsigned,unsigned,int,long long,long long,long long>;
    std::map<Tile,std::size_t> tiles;
    std::vector<SoundVoice> fresh;
    const auto cell=[&](double v){return static_cast<long long>(std::floor(v/config.clusterM));};
    for (const auto& s:inputs) {
        if (s.layer!=l.layer || (contact(s.kind) && (restored || (s.eventTick && s.eventTick!=tick)))) continue;
        if (!seen.insert(identity(s)).second) {++report.duplicates;continue;}
        if (s.kind==SoundKind::Drop && s.impulseNs>0) {
            const Tile k{s.region,s.layer,s.material,cell(s.position.x),cell(s.position.y),cell(s.position.z)};
            const auto entry=tiles.emplace(k,fresh.size());
            if (!entry.second) {
                auto& v=fresh[entry.first->second];
                v.source.impulseNs+=s.impulseNs;
                ++v.contacts;++report.merged;
                continue;
            }
        }
        fresh.push_back({s});
    }
    struct Candidate {SoundVoice v;double score;bool start;};
    std::vector<Candidate> candidates;
    const auto add=[&](SoundVoice v,bool start) {
        const auto& a=v.source;
        const Point3 p=a.position-l.position;
        const double distance=std::sqrt(p.SquaredLength());
        const auto& curve=config.sound[unsigned(a.kind)];
        const double pitch=curve.pitch*tone(a);
        const double blocked=1-.86*a.occlusion;
        const double level=strength(a)*curve.gain*blocked/(1+.38*distance);
        const double alpha=1-std::exp(-f.dt/config.fadeS);
        const double desired=v.releasing?0:level;
        const double cutoff=std::clamp(13500*curve.brightness*blocked*
            (1-wet*(l.material==3?.985:l.material==2?.965:.94))/(1+.05*distance),160.,19000.);
        const auto mix=[&](double old,double next){return start?next:old+alpha*(next-old);};
        v.gain=contact(a.kind)?level:v.gain+alpha*(desired-v.gain);
        v.pan=mix(v.pan,std::clamp((l.right.x*p.x+l.right.y*p.y+l.right.z*p.z)/std::max(.25,distance),-1.,1.));
        v.pitch=mix(v.pitch,pitch);v.cutoffHz=mix(v.cutoffHz,cutoff);
        if (v.releasing && v.gain<.0005) return;
        const double decay=contact(a.kind)?std::exp(-3*v.age/v.duration):1;
        const double importance=(contact(a.kind)?1.:2.)*curve.priority;
        candidates.push_back({v,importance*std::max(desired,v.gain)*decay,start});
    };
    std::set<std::uint64_t> held;
    for (auto& v:fresh) {
        const bool shot=contact(v.source.kind);
        auto old=voices.end();
        if (!shot) old=std::find_if(voices.begin(),voices.end(),[&](const auto& b){
            return identity(v.source)==identity(b.source);
        });
        const bool start=old==voices.end();
        if (strength(v.source)<(start || old->releasing?config.on:config.off)) continue;
        if (start) {
            v.serial=++serial;
            v.duration=shot?(v.source.kind==SoundKind::Foot?.39:.065):0;
        } else {
            const auto src=v.source;v=*old;v.source=src;v.releasing=false;v.age+=f.dt;
            held.insert(v.serial);
        }
        add(v,start);
    }
    for (auto v:voices) if (!held.count(v.serial) && v.source.layer==l.layer) {
        v.age+=f.dt;
        if (contact(v.source.kind)) {
            if (v.age>=v.duration-1.e-10) continue;
        } else v.releasing=true;
        add(v,false);
    }
    std::stable_sort(candidates.begin(),candidates.end(),[](const Candidate& a,const Candidate& b){
        return a.score!=b.score?a.score>b.score:a.v.serial<b.v.serial;
    });
    voices.clear();
    for (const auto& c:candidates) {
        if (voices.size()>=config.voices) {
            if (c.start) ++report.skipped;else ++report.stolen;
        } else {
            voices.push_back(c.v);
            if (c.start) ++report.started;
        }
    }
    return true;
}
}
