#include "FluidJenda/Thermal.h"
#include <cstring>
#include <limits>
#include <utility>

namespace FluidJenda {
namespace {
using Word=std::uint64_t;
constexpr Word signature=0x0000000154484a46ULL; // FJHT, version 1
constexpr std::size_t words=5+9+10+14+1;
static_assert(words*8==ThermalChamber::StateBytes);
static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
Word checksum(const ThermalChamber::Bytes& data)
{
    Word h=14695981039346656037ULL;
    for (std::size_t i=0;i<8*(words-1);++i) h=(h^data[i])*1099511628211ULL;
    return h;
}
}
template<class Self,class Visitor>
void ThermalChamber::Fields(Self& a,Visitor visit)
{
    auto& c=a.cfg;
    auto& b=a.book;
    visit(c.waterKg);visit(c.waterK);visit(c.iceFraction);visit(c.bodyK);visit(c.bodyCapacity);
    visit(c.conductance);visit(c.lidK);visit(c.headM3);visit(c.pressurePa);
    visit(a.pool.kg);visit(a.pool.h);visit(a.nearGas.kg);visit(a.nearGas.h);visit(a.farGas.kg);
    visit(a.farGas.h);visit(a.bodyJ);visit(a.film);visit(a.mist);visit(a.time);
    visit(b.heaterJ);visit(b.ambientJ);visit(b.dissipationJ);visit(b.bodyToPoolJ);visit(b.lidJ);
    visit(b.evaporatedKg);visit(b.boiledKg);visit(b.condensedKg);visit(b.returnedKg);
    visit(b.exhaustKg);visit(b.exhaustJ);visit(b.transportKg);visit(b.transportJ);visit(b.throughputJ);
}
ThermalChamber::Bytes ThermalChamber::Save() const
{
    if (!Valid()) return {};
    Bytes data;
    const auto put=[&](Word w){for (unsigned i=0;i<8;++i) data.push_back(std::uint8_t(w>>(8*i)));};
    put(signature);put(words);put(cfg.map);put(tick);put(nextId);
    Fields(*this,[&](double v){Word w;std::memcpy(&w,&v,8);put(w);});
    if (data.size()!=8*(words-1)) return {};
    put(checksum(data));
    return data;
}
bool ThermalChamber::Restore(const Bytes& data,std::uint32_t expected)
{
    if (data.size()!=8*words) return false;
    std::size_t i=0;
    const auto get=[&](){
        Word w=0;
        for (unsigned j=0;j<8;++j) w|=Word(data[i++])<<(8*j);
        return w;
    };
    if (get()!=signature || get()!=words || get()!=expected) return false;
    ThermalChamber a;
    a.cfg.map=expected;a.tick=get();a.nextId=get();
    Fields(a,[&](double& v){Word w=get();std::memcpy(&v,&w,8);});
    if (get()!=checksum(data) || !a.Valid()) return false;
    *this=std::move(a);
    return true;
}
}
