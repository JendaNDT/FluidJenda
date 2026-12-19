#include "FluidJenda/Region.h"
#include "FluidJenda/SurfaceExchange.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <type_traits>
#include <utility>

namespace FluidJenda {
// FJRG 2. Integers and binary64 are little endian. Fixed block order, exact
// lengths and per-block versions. Never copy a pointer, padding or solver scratch.
class RegionCodec {
    using Bytes=Region::Bytes;
    using U32=std::uint32_t;
    using U64=std::uint64_t;
    static constexpr U32 magic=0x47524a46,version=2;
    static constexpr std::size_t limit=96*1024*1024;
    static U32 hash(const Bytes& b,std::size_t n) {
        U32 value=2166136261u;
        for (std::size_t i=0;i<n;++i) value=(value^b[i])*16777619u;
        return value;
    }
    template<bool load> struct Stream {
        using Buffer=std::conditional_t<load,const Bytes,Bytes>;
        Buffer& data;
        std::size_t pos=0,end=limit;
        bool ok=true;
        void validate(bool valid) { if (!valid) ok=false; }
        template<class T> void scalar(T& value) {
            using V=std::remove_cv_t<T>;
            static_assert(std::is_arithmetic_v<V> && sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
            constexpr int n=std::is_same_v<V,bool>?1:(sizeof(V)<=4?4:8);
            if (!ok || pos>end || n>end-pos) {ok=false;return;}
            U64 bits=0;
            if constexpr(load) {
                for (int i=0;i<n;++i) bits|=U64(data[pos++])<<(8*i);
                if constexpr(std::is_same_v<V,double>) std::memcpy(&value,&bits,8);
                else if constexpr(std::is_same_v<V,bool>) {validate(bits<=1);value=bits==1;}
                else if constexpr(std::is_signed_v<V>) {
                    validate(bits<=U64(INT32_MAX)+1);
                    value=ok?int(std::int64_t(bits)-1):0;
                } else value=static_cast<V>(bits);
            } else {
                if constexpr(std::is_same_v<V,double>) std::memcpy(&bits,&value,8);
                else if constexpr(std::is_signed_v<V>) {validate(value>=-1);bits=U64(std::int64_t(value)+1);}
                else bits=U64(value);
                for (int i=0;i<n;++i) data.push_back(static_cast<std::uint8_t>(bits>>(8*i)));
                pos+=n;
            }
            if constexpr(std::is_same_v<V,double>) validate(std::isfinite(value));
        }
        template<class... Ts> void io(Ts&... values) { (scalar(values),...); }
        template<class P> void point(P& p) {io(p.x,p.y,p.z);validate(std::isfinite(p.SquaredLength()));}
        template<class Fn> void block(U32 tag,Fn fn) {
            if (!ok) return;
            U32 kind=tag,format=1,length=0;
            io(kind,format,length);
            if (!ok || kind!=tag || format!=1 || length>end-pos) {ok=false;return;}
            const auto start=pos,outer=end;
            if constexpr(load) end=start+length;
            fn();
            if constexpr(load) {validate(pos==end);end=outer;}
            else if (ok) {
                length=static_cast<U32>(pos-start);
                for (int i=0;i<4;++i) data[start-4+i]=static_cast<std::uint8_t>(length>>(8*i));
            }
        }
        template<class Array,class Fn> void list(Array& a,std::size_t maximum,std::size_t bytes,Fn fn) {
            validate(a.size()<=maximum);
            U32 count=static_cast<U32>(a.size());
            io(count);
            if (!ok || count>maximum || count>(end-pos)/bytes) {ok=false;return;}
            if constexpr(load) a.resize(count);
            for (auto& item:a) {if (!ok) break;fn(item);}
        }
        template<class M> void material(M& m) {
            int id=m.Id();
            double rho=m.DensityKgM3(),mu=m.DynamicViscosityPaS();
            io(id,rho,mu);
            if constexpr(load) {
                if (id==1) m=FluidMaterial::Water();
                else if (id==2) m=FluidMaterial::Oil();
                else if (id==3) m=FluidMaterial::Honey();
                else validate(FluidMaterial::TryCustom(id,rho,mu,m));
            }
            validate(id==m.Id() && rho==m.DensityKgM3() && mu==m.DynamicViscosityPaS());
        }
        template<class T> void cell(T& c) {
            auto& w=c.water;
            io(c.bed,c.east,c.north,c.solid,w.h,w.qx,w.qy);
            validate(c.Valid() &&
                  std::isfinite(c.bed+w.h) && (w.h==0 || std::isfinite(w.qx/w.h+w.qy/w.h)));
        }
        template<class State> void flow(State& s) {
            int nx=0,ny=0;
            double dx=0;
            FluidMaterial fluid;
            if constexpr(!load) {
                nx=s.grid->nx;ny=s.grid->ny;dx=s.grid->dx;fluid=s.grid->Material();
            }
            io(nx,ny,dx);material(fluid);
            if (!ok || nx<1 || ny<1 || dx<=0 || U64(nx)*ny>1048576 ||
                U64(nx)*ny>(end-pos)/49) {ok=false;return;}
            if constexpr(load) s.grid=std::make_unique<Flow>(nx,ny,dx,fluid);
            auto& f=*s.grid;
            if (f.cells.size()!=std::size_t(nx)*ny) {ok=false;return;}
            io(f.time,f.lastDt,f.added,f.lost,f.roughness,f.dry,f.openEast,f.downstreamLevel,
               f.section,f.crossed,f.steps,f.evaluations,f.retries,f.badCell);
            validate(f.time>=0 && f.lastDt>=0 && f.dry>=0 && f.roughness>=0 && f.section<nx &&
                  f.added>=0 && f.lost>=0 && f.steps<UINT64_MAX && f.evaluations<UINT64_MAX && f.retries<UINT64_MAX);
            for (auto& c:f.cells) {if (!ok) return;cell(c);}
            list(f.sources,65536,36,[&](auto& src){
                io(src.begin,src.end,src.first,src.last,src.cell);
                validate(src.begin>=0 && src.end>src.begin && (src.cell==-1 ||
                    (src.cell>=0 && src.cell<nx*ny && !f.cells[src.cell].solid)));
            });
            const auto face=[&](auto& a){io(a.volume,a.normal,a.tangent,a.active);};
            list(f.westFlux,ny,25,face);list(f.sectionFlux,ny,25,face);
            list(f.westGhost,ny,49,[&](auto& c){cell(c);});
            list(f.exchange,ny,25,face);
            const auto complete=[&](const auto& a){return a.empty() || a.size()==std::size_t(ny);};
            validate(complete(f.westFlux) && complete(f.sectionFlux) && complete(f.westGhost) &&
                  complete(f.exchange) && (f.sectionFlux.empty() || f.section>0) &&
                  (f.westGhost.empty() || f.westFlux.empty()) && std::isfinite(f.Volume()));
            if (ok) for (std::size_t i=0;i<f.westFlux.size();++i)
                validate(!f.westFlux[i].active || !f.cells[i*nx].solid);
        }
        template<class T> void modes(T& waves) {
            WavePool p=waves.Pool();
            io(p.length,p.width,p.depth,p.modesX,p.modesY,p.tension);
            material(p.fluid);
            if (!ok || p.modesX<1 || p.modesY<1 || U64(p.modesX)*p.modesY>(end-pos)/16) {ok=false;return;}
            if constexpr(load) validate(waves.Reset(p));
            if (!ok || !waves.Ready()) {ok=false;return;}
            io(waves.elapsed);
            for (auto& m:waves.modes) io(m.height,m.speed);
            validate(waves.elapsed>=0 && waves.modes[0].height==0 && waves.modes[0].speed==0 &&
                  std::isfinite(waves.EnergyJ()));
        }
        template<class T> void body(T& t) {
            SurfaceWaves initial;
            if constexpr(load) modes(initial); else modes(t.waves);
            if (!ok) return;
            auto c=t.cfg;
            if constexpr(load) c.pool=initial.Pool();
            io(c.rim,c.x,c.y,c.side,c.height,c.draft,c.offset,c.speed,c.damper,c.sphere,c.feedback,
               c.radius,c.stoneDensity,c.hull,c.hullX,c.hullY,c.hullSpeed,c.hullMass,c.resistance);
            if constexpr(load) {
                if (!ok || !t.Start(c)) {ok=false;return;}
                t.waves=std::move(initial);
            }
            auto& r=t.state;
            io(r.time,r.z,r.v,r.level,r.displaced,r.hullX,r.hullSpeed,r.verticalForce,r.dragX,
               r.driveWork,r.bedImpulse,r.waveJ,r.totalJ,r.viscousJ,r.contactJ,r.bedLossJ,
               r.workError,r.impulseError,r.resting,t.released);
            auto test=r;
            const auto close=[](double a,double b){return std::abs(a-b)<=1.e-12*std::max(1.,std::abs(a));};
            validate(r.time==t.waves.Time() && r.viscousJ>=0 && r.contactJ>=-1.e-12 && r.bedLossJ>=-1.e-12 &&
                r.bedImpulse>=0 && (!r.resting || (c.sphere && r.z==c.radius && r.v==0)) &&
                (!t.released || c.hull) && (!c.hull || (r.hullX>=.08 && r.hullX<=c.pool.length-.08 &&
                (std::abs(c.hullY-c.y)>.035+c.side/2 || std::abs(r.hullX-c.x)>.08+c.side/2))) &&
                t.Measure(test,t.waves) && close(test.level,r.level) && close(test.displaced,r.displaced) &&
                close(test.totalJ,r.totalJ) && close(test.waveJ,r.waveJ));
        }
        template<class P> void particle(P& p) {point(p.position);point(p.velocity);}
        template<class T> void liquid(T& l) {
            auto cfg=l.cfg;
            point(cfg.lower);point(cfg.upper);point(cfg.gravity);
            io(cfg.spacing,cfg.smoothing,cfg.iterations,cfg.mirrorWalls,cfg.smoothingHz,
               cfg.separation.strength,cfg.separation.distance,cfg.contactRadius,cfg.physicalViscosity,
               cfg.capillarity.tensionNm,cfg.capillarity.wetFloor,cfg.capillarity.contactAngleDeg);
            material(cfg.material);
            if constexpr(load) {
                std::vector<LiquidParticle> particles;
                list(particles,100000,48,[&](auto& p){particle(p);});
                if (!ok || !l.Configure(cfg,std::move(particles))) {ok=false;return;}
            } else {
                validate(l.nx>0);
                list(l.state,100000,48,[&](const auto& p){particle(p);});
            }
            io(l.elapsed);point(l.impulse);point(l.angularImpulse);point(l.densityImpulse);
            io(l.upward,l.upwardDensity);
            validate(l.elapsed>=0 && l.upward>=0 && l.upwardDensity>=0);
        }
        template<class T> void ledger(T& s) {
            const double time=s.grid?s.grid->time:s.tank->Read().time;
            U64 last=0;
            list(s.particleIds,100000,8,[&](auto& v){io(v);validate(v>last && v<s.nextId);last=v;});
            U64 due=s.tick;
            list(s.pending,100000,64,[&](auto& d) {
                io(d.id,d.dueTick);particle(d.particle);
                validate(d.id>last && d.id<s.nextId && d.dueTick>=due);
                last=d.id;due=d.dueTick;
                validate(d.dueTick!=UINT64_MAX && s.ValidDropSite(d.particle));
            });
            if (ok) validate(s.ReservationsSeparated());
            validate(s.particleIds.size()==(s.drops?s.drops->state.size():0) &&
                  s.pending.size()+s.particleIds.size()<=100000);
            last=0;
            list(s.lastEvents,100000,64,[&](auto& e){
                io(e.id,e.tick,e.time);point(e.position);io(e.mass,e.pressure);
                validate(s.drops && e.id>last && e.id<s.nextId && e.tick>0 && e.tick<=s.tick &&
                    e.time>=0 && e.time<=time && e.mass>0 && e.pressure>=0 &&
                    !std::binary_search(s.particleIds.begin(),s.particleIds.end(),e.id) &&
                    (s.pending.empty() || e.id<s.pending.front().id));
                last=e.id;
            });
        }
        template<class T> void visit(T& s,U32 expected) {
            U32 header=magic,format=version;
            U32 flags=(s.grid?1:0)|(s.waves?2:0)|(s.drops?4:0)|(s.tank?8:0)|(s.foam?16:0);
            io(header,format,s.map,flags);
            if (!ok || header!=magic || format!=version || s.map!=expected ||
                !(flags==1 || flags==3 || flags==7 || flags==8 || flags==17 || flags==19 || flags==23)) {ok=false;return;}
            block(1,[&](){
                io(s.id,s.layer,s.revision,s.tick,s.nextId,s.randomState);point(s.origin);
                auto& d=s.detail;
                io(d.distant,d.nearX,d.nearY,d.farX,d.farY,d.enter,d.leave,d.removedJ);
                validate(s.nextId>0 && s.randomState>0 && s.revision<UINT64_MAX && s.tick<UINT64_MAX &&
                      d.farX>0 && d.farY>0 && (d.farX>1 || d.farY>1) && d.farX<=d.nearX && d.farY<=d.nearY &&
                      d.nearX<=512 && d.nearY<=512 && d.enter>=0 && d.leave>d.enter && d.removedJ>=0);
            });
            if (flags&1) block(2,[&](){flow(s);});
            if (flags&2) block(3,[&](){
                if constexpr(load) s.waves.emplace();
                modes(*s.waves);
                validate(ok && SurfaceExchange::Classify(*s.grid,*s.waves)==PoolStatus::Coupled);
            });
            if (flags&4) block(4,[&](){
                if constexpr(load) s.drops.emplace();
                liquid(*s.drops);
                validate(s.drops->Material()==s.grid->Material() && std::abs(s.drops->Time()-s.grid->time)<=1.e-9);
            });
            if (flags&8) block(5,[&](){
                if constexpr(load) s.tank.emplace();
                body(*s.tank);
            });
            block(6,[&](){ledger(s);});
            if (flags&16) block(7,[&](){
                if constexpr(load) s.foam.emplace();
                auto& a=*s.foam;
                auto& c=a.cfg;
                io(s.inlet,a.nx,a.ny,a.dx,a.material,a.time,c.halfLife,c.start,c.stop,
                   c.areaPerJ,c.rise,c.maxDepth);
                validate(!s.inlet || (s.drops && s.id!=s.inlet));
                auto& b=a.balance;
                io(b.generated,b.returned,b.decayed,b.dried,b.saturated,b.vented,b.discarded);
                list(a.patches,s.grid->cells.size(),57,[&](auto& p){
                    io(p.area,p.active,p.source,p.since,p.duration);point(p.position);
                });
                list(a.bubbles,65536,48,[&](auto& q){
                    point(q.position);io(q.radius,q.rise,q.air);
                });
                validate(ok && a.Compatible(*s.grid));
            });
            else validate(!s.inlet);
        }
    };
public:
    static Bytes encode(const Region& s) {
        Bytes bytes;
        Stream<false> writer{bytes};
        writer.visit(s,s.map);
        if (!writer.ok) return {};
        auto sum=hash(bytes,bytes.size());
        writer.io(sum);
        if (!writer.ok) return {};
        return bytes;
    }
    static bool decode(Region& target,const Bytes& bytes,U32 map) {
        if (bytes.size()<20 || bytes.size()>limit) return false;
        U32 sum=0;
        Stream<true> tail{bytes,bytes.size()-4,bytes.size()};
        tail.io(sum);
        if (sum!=hash(bytes,bytes.size()-4)) return false;
        Region trial;
        Stream<true> reader{bytes,0,bytes.size()-4};
        reader.visit(trial,map);
        if (!reader.ok || reader.pos!=reader.end) return false;
        target=std::move(trial);
        return true;
    }
};
Region::Bytes Region::Save() const {return RegionCodec::encode(*this);}
bool Region::Restore(const Bytes& b,std::uint32_t expected) {return RegionCodec::decode(*this,b,expected);}
}
