#include "FluidJenda/Thermal.h"
#include "FluidJenda/Mixture.h"
#include "FluidJenda/Region.h"
#include "FluidJenda/SurfaceExchange.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace FluidJenda {
namespace {
using W=WaterHeat;
constexpr double area=.01,dropKg=.0001;
double liquidH(double k) { return W::LiquidCp*(k-W::MeltK); }
double initialH(const HeatSetup& s)
{
    return s.waterKg*(s.waterK<W::MeltK ? -W::Fusion+W::IceCp*(s.waterK-W::MeltK)
                                           : liquidH(s.waterK)-s.iceFraction*W::Fusion);
}
bool validSetup(const HeatSetup& c)
{
    return c.map && c.waterKg>=.02 && c.waterKg<=1 && c.waterK>=253.15 && c.waterK<=W::BoilK &&
        c.iceFraction>=0 && c.iceFraction<=1 && (c.waterK>=W::MeltK || c.iceFraction==1) &&
        (c.waterK<=W::MeltK || c.iceFraction==0) && c.bodyK>=253.15 && c.bodyK<=473.15 &&
        c.bodyCapacity>=1 && c.bodyCapacity<=1.e6 && c.conductance>=0 && c.conductance<=1.e5 &&
        c.headM3>=.0001 && c.headM3<=1 && c.lidK>=W::MeltK && c.lidK<=W::BoilK &&
        c.pressurePa==W::PressurePa;
}
bool impact(double mass,double& impulse)
{
    // Instantaneous v58 receiving grid, reconstructed at the reference density.
    // Charge the returned mass only once, from the accepted receipt.
    const double depth=mass/(1000*area);
    Flow grid(10,10,.01);
    for (auto& cell:grid.cells) cell.water.h=depth;
    ParticleSettings settings;
    settings.spacing=std::cbrt(dropKg/1000);
    ParticleLiquid drop;
    SurfaceWaves waves;
    ImpactReport result;
    if (!drop.Reset(settings,{{{.055,.055,depth},{0,0,-std::sqrt(2*9.81*.05)}}}) ||
        !waves.Reset({.1,.1,depth,12,12}) ||
        !SurfaceExchange{}.LandWaves(grid,drop,{0},waves,result) ||
        result.events.size()!=1 || std::abs(result.receipt.massKg-dropKg)>1.e-12) return false;
    impulse=result.events.front().pressureNs;
    return true;
}
}

bool WaterHeat::Liquid(double k,WaterProperties& out)
{
    if (!(k>=MeltK && k<=BoilK)) return false;
    struct Row { double k,rho,mu,conductivity; };
    static constexpr Row table[]={{273.15,999.84,.001792,.561},{277.15,999.97,.001567,.568},
        {293.15,998.21,.001002,.598},{313.15,992.22,.000653,.628},{333.15,983.2,.000466,.651},
        {353.15,971.8,.000354,.670},{373.15,958.4,.000282,.679}};
    for (unsigned i=1;i<sizeof(table)/sizeof(*table);++i) if (k<=table[i].k) {
        const auto a=table[i-1],b=table[i];
        const double t=(k-a.k)/(b.k-a.k);
        out={a.rho+t*(b.rho-a.rho),a.mu+t*(b.mu-a.mu),a.conductivity+t*(b.conductivity-a.conductivity)};
        return true;
    }
    return false;
}
double WaterHeat::SaturationKgM3(double k)
{
    if (!(k>=MeltK && k<=BoilK)) return 0;
    const double c=k-MeltK;
    const double pa=std::min(PressurePa,611.21*std::exp((18.678-c/234.5)*c/(257.14+c)));
    return pa/(461.5*k);
}

HeatStatus ThermalChamber::Reset(const HeatSetup& setup,FluidMaterial material)
{
    if (material!=FluidMaterial::Water() || setup.pressurePa!=W::PressurePa) return HeatStatus::Unsupported;
    if (!validSetup(setup)) return HeatStatus::Invalid;
    ThermalChamber a;
    a.cfg=setup;
    a.pool={setup.waterKg,initialH(setup)};
    a.bodyJ=setup.bodyCapacity*(setup.bodyK-W::MeltK);
    if (!a.Valid()) return HeatStatus::Invalid;
    *this=std::move(a);
    return HeatStatus::Ok;
}
HeatStatus ThermalChamber::ImportPool(const Region& r)
{
    if (!r.grid || r.drops || r.tank || !r.pending.empty() || r.inlet) return HeatStatus::Unsupported;
    HeatSetup c;
    c.map=r.map;
    c.waterKg=r.grid->Material().MassKg(r.grid->Volume());
    return Reset(c,r.grid->Material());
}
HeatStatus ThermalChamber::ImportMixture(const Mixture& m)
{
    const auto a=m.Totals().kg;
    if (a.other!=0 || a.reserve!=0) return HeatStatus::Unsupported;
    HeatSetup c;
    c.waterKg=a.water;
    return Reset(c);
}

HeatSample ThermalChamber::Sample() const
{
    HeatSample a;
    if (!(pool.kg>0)) return a;
    const double h=pool.h/pool.kg;
    a.waterK=W::MeltK+(h< -W::Fusion?(h+W::Fusion)/W::IceCp:std::max(0.,h)/W::LiquidCp);
    a.bodyK=W::MeltK+bodyJ/cfg.bodyCapacity;
    a.iceKg=std::clamp(-pool.h/W::Fusion,0.,pool.kg);
    a.liquidKg=pool.kg-a.iceKg;
    a.gasNearKg=nearGas.kg;
    a.gasFarKg=farGas.kg;
    a.vaporKg=nearGas.kg+farGas.kg;
    a.filmKg=film;
    a.mistKg=mist;
    // Qext approximately 2 for 10 micrometre droplets in visible light.
    a.mistExtinctionPerM=3*2*mist/(4*1.e-5*1000*(.5*cfg.headM3));
    a.time=time;
    a.ledger=book;
    const double total=pool.kg+a.vaporKg+film+mist;
    a.iceFraction=a.iceKg/total;
    a.liquidFraction=(a.liquidKg+film+mist)/total;
    a.vaporFraction=a.vaporKg/total;
    a.energyJ=pool.h+nearGas.h+farGas.h+(film+mist)*liquidH(cfg.lidK)+bodyJ;
    a.errorJ=a.energyJ-initialH(cfg)-cfg.bodyCapacity*(cfg.bodyK-W::MeltK)
        -book.heaterJ-book.ambientJ-book.dissipationJ+book.lidJ+book.exhaustJ-book.transportJ;
    a.errorKg=total+book.exhaustKg-cfg.waterKg-book.transportKg;
    const double k=std::clamp(a.waterK,W::MeltK,W::BoilK);
    W::Liquid(k,a.liquid);
    a.humidity=2*nearGas.kg/(cfg.headM3*W::SaturationKgM3(k));
    // Equivalent ice volume per unit area and a fractional open-water mask.
    auto& s=a.surface;
    s.iceDepthM=a.iceKg/(area*W::IceDensity);
    s.waterEquivalentM=pool.kg/(area*1000);
    s.displacedM3=a.iceKg/a.liquid.density;
    s.levelM=a.liquidKg/(area*a.liquid.density)+s.iceDepthM;
    s.flowFactor=a.liquidKg/pool.kg;
    s.freeAreaM2=area*s.flowFactor;
    return a;
}
double ThermalChamber::MaxStep(const HeatInput& u) const
{
    if (!pool.kg || !(u.heaterW>=0 && u.dissipationW>=0 && u.evaporationM3s>=0 &&
        u.mixingM3s>=0 && u.condensationM3s>=0 && u.ventM3s>=0 && u.mistFraction>=0 && u.mistFraction<=1 &&
        std::isfinite(u.heaterW+std::abs(u.ambientW)+u.dissipationW+u.evaporationM3s+
                      u.mixingM3s+u.condensationM3s+u.ventM3s))) return 0;
    const auto a=Sample();
    const double cp=pool.kg*W::IceCp;
    const double conduction=cfg.conductance*(1/cp+1/cfg.bodyCapacity);
    const double gas=2*(u.evaporationM3s+2*u.mixingM3s+u.condensationM3s+u.ventM3s)/cfg.headM3;
    const double viscous=4*a.liquid.viscosity/(a.liquid.density*.01*.01);
    return .45/std::max({.45,conduction,gas,viscous});
}
void ThermalChamber::Emit(HeatEventKind kind,double kg,double heat,double impulse)
{
    if (kg>0) events.push_back({kind,nextId++,tick,time,kg,heat,impulse});
}
ThermalChamber::Portion ThermalChamber::Take(Portion& p,double kg)
{
    if (!(kg>0)) return {};
    if (kg>=p.kg) {const auto all=p;p={};return all;}
    Portion amount{kg,p.h*(kg/p.kg)};
    p.kg-=kg;p.h-=amount.h;
    return amount;
}
bool ThermalChamber::Integrate(double dt,const HeatInput& u)
{
    if (!(dt>0 && dt<=MaxStep(u) && time+dt>time) || tick==UINT64_MAX || nextId>UINT64_MAX-8) return false;
    events.clear();
    time+=dt;++tick;
    const auto before=Sample();
    const double q=dt*cfg.conductance*(before.bodyK-before.waterK);
    bodyJ-=q;book.bodyToPoolJ+=q;
    book.heaterJ+=dt*u.heaterW;book.ambientJ+=dt*u.ambientW;book.dissipationJ+=dt*u.dissipationW;
    pool.h+=q+dt*(u.heaterW+u.ambientW+u.dissipationW);
    book.throughputJ+=std::abs(q)+dt*(u.heaterW+std::abs(u.ambientW)+u.dissipationW);
    const double zone=.5*cfg.headM3;
    const auto emitVapor=[&](double kg,double k,HeatEventKind kind) {
        const double energy=kg*W::SteamH(k);
        pool.kg-=kg;pool.h-=energy;
        nearGas.kg+=kg;nearGas.h+=energy;
        book.throughputJ+=energy;
        Emit(kind,kg,energy);
    };
    if (pool.h>pool.kg*W::AtBoil) {
        const double kg=(pool.h-pool.kg*W::AtBoil)/W::Vaporization;
        if (kg>pool.kg-.01) return false;
        emitVapor(kg,W::BoilK,HeatEventKind::Boil);
        pool.h=pool.kg*W::AtBoil;
        book.boiledKg+=kg;
    } else if (pool.h>0 && pool.h<pool.kg*W::AtBoil && u.evaporationM3s>0) {
        const double k=std::min(W::BoilK,W::MeltK+pool.h/(pool.kg*W::LiquidCp));
        const double deficit=std::max(0.,W::SaturationKgM3(k)-nearGas.kg/zone);
        const double kg=std::min({dt*u.evaporationM3s*deficit,pool.h/W::SteamH(k),pool.kg-.01});
        if (kg>0) {emitVapor(kg,k,HeatEventKind::Evaporate);book.evaporatedKg+=kg;}
    }
    const double diff=(nearGas.kg-farGas.kg)*u.mixingM3s*dt/zone;
    auto& dst=diff>0?farGas:nearGas;
    const auto exchange=Take(diff>0?nearGas:farGas,std::abs(diff));
    dst.kg+=exchange.kg;dst.h+=exchange.h;
    const double excess=std::max(0.,farGas.kg/zone-W::SaturationKgM3(cfg.lidK));
    const auto dew=Take(farGas,excess*u.condensationM3s*dt);
    const double release=dew.h-dew.kg*liquidH(cfg.lidK);
    // Deposit suspended droplets onto the cold collector over a 2 s time scale.
    // Mist and film share the lid thermostat. No second latent heat release.
    const double captured=mist*(-std::expm1(-.5*dt));
    mist+=dew.kg*u.mistFraction-captured;
    film+=dew.kg*(1-u.mistFraction)+captured;
    book.condensedKg+=dew.kg;
    book.lidJ+=release;book.throughputJ+=release;
    Emit(HeatEventKind::Condense,dew.kg,release);
    const auto lost=Take(farGas,farGas.kg*u.ventM3s*dt/zone);
    book.exhaustKg+=lost.kg;book.exhaustJ+=lost.h;
    Emit(HeatEventKind::Exhaust,lost.kg,lost.h);
    // At most one drop per fixed step. Excess stays on the lid.
    if (film>=dropKg && pool.h>=0) {
        double impulse=0;
        if (!impact(pool.kg,impulse)) return false;
        const double h=liquidH(cfg.lidK)*dropKg;
        film-=dropKg;pool.kg+=dropKg;pool.h+=h;
        book.returnedKg+=dropKg;
        Emit(HeatEventKind::Drip,dropKg,h,impulse);
    }
    const double change=Sample().iceKg-before.iceKg;
    if (change!=0) Emit(change>0?HeatEventKind::Freeze:HeatEventKind::Melt,std::abs(change),std::abs(change)*W::Fusion);
    return Valid();
}
bool ThermalChamber::Step(double dt,const HeatInput& u) { return Advance(1,dt,u); }
bool ThermalChamber::Advance(unsigned count,double dt,const HeatInput& u)
{
    if (!count || count>100000 || !pool.kg) return false;
    ThermalChamber next=*this;
    next.events.clear();
    std::vector<HeatEvent> batch;
    for (unsigned i=0;i<count;++i) {
        if (!next.Integrate(dt,u)) return false;
        if (count>1) batch.insert(batch.end(),next.events.begin(),next.events.end());
    }
    if (count>1) next.events=std::move(batch);
    *this=std::move(next);
    return true;
}
bool ThermalChamber::TransferTo(ThermalChamber& dest,double kg)
{
    if (&dest==this || !pool.kg || !dest.pool.kg || time!=dest.time ||
        !(kg>0 && kg<=Sample().liquidKg && pool.kg-kg>=.01)) return false;
    ThermalChamber a=*this,b=dest;
    const double h=kg*std::max(0.,pool.h/pool.kg);
    a.pool.kg-=kg;a.pool.h-=h;a.book.transportKg-=kg;a.book.transportJ-=h;
    b.pool.kg+=kg;b.pool.h+=h;b.book.transportKg+=kg;b.book.transportJ+=h;
    if (!a.Valid() || !b.Valid()) return false;
    *this=std::move(a);dest=std::move(b);
    return true;
}
}

namespace FluidJenda {
struct ThermalDrying {
    static HeatStatus Remove(Mixture& m,double kg,DryingReceipt& r)
    {
        if (m.cfg.kind!=PairKind::Solution || m.cfg.temperatureC!=20) return HeatStatus::Unsupported;
        if (!(kg>0 && kg<m.initialWater)) return HeatStatus::Invalid;
        auto trial=m;
        const int start=m.n*m.n*(m.nz-1);
        double available=0;
        for (int i=start;i<int(m.cells.size());++i) available+=m.cells[i].water;
        if (!(kg<available)) return HeatStatus::Invalid;
        for (int i=start;i<int(m.cells.size());++i) trial.cells[i].water*=1-kg/available;
        trial.initialWater-=kg;
        if (!trial.Valid()) return HeatStatus::Invalid;
        const double vapor=kg*WaterHeat::SteamH(WaterHeat::ReferenceK);
        m=std::move(trial);
        r={kg,0,vapor,vapor-kg*liquidH(WaterHeat::ReferenceK)};
        return HeatStatus::Ok;
    }
};
HeatStatus DrySolution(Mixture& m,double kg,DryingReceipt& r) { return ThermalDrying::Remove(m,kg,r); }

bool ThermalChamber::Valid() const
{
    if (!validSetup(cfg) || !nextId || tick==UINT64_MAX || !(time>=0 && std::isfinite(time)) ||
        (tick==0)!=(time==0) || !(pool.kg>=.01 && pool.kg<=1 && film>=0 && film<=1 && mist>=0 && mist<=1)) return false;
    const auto gasOK=[&](Portion p) {
        return p.kg>=0 && p.kg<=.5*cfg.headM3*W::PressurePa/(461.5*W::BoilK) &&
            (p.kg>0 || p.h==0) && p.h>=p.kg*W::SteamH(W::MeltK)-1.e-8 &&
            p.h<=p.kg*W::SteamH(W::BoilK)+1.e-8;
    };
    if (!gasOK(nearGas) || !gasOK(farGas)) return false;
    const auto a=Sample();
    if (!(a.waterK>=253.15-1.e-9 && a.waterK<=W::BoilK+1.e-9 && a.bodyK>=253.15-1.e-9 &&
          a.bodyK<=473.15+1.e-9 && std::isfinite(book.throughputJ+std::abs(book.bodyToPoolJ)))) return false;
    for (double x:{book.heaterJ,book.dissipationJ,book.lidJ,book.evaporatedKg,book.boiledKg,
                   book.condensedKg,book.returnedKg,book.exhaustKg,book.exhaustJ,book.throughputJ})
        if (!(x>=0 && std::isfinite(x))) return false;
    return std::abs(book.evaporatedKg+book.boiledKg-book.condensedKg-a.vaporKg-book.exhaustKg)<=1.e-10 &&
        std::abs(book.condensedKg-book.returnedKg-film-mist)<=1.e-10 && std::abs(a.errorKg)<=1.e-10 &&
        std::abs(a.errorJ)<=1.e-6+1.e-10*book.throughputJ;
}
}
