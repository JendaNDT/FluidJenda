#include "FluidJenda/Flow.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda
{
namespace
{
constexpr double g = 9.81;
double pressure(double h) { return g*h*h/2; }
bool valid(State s)
{
    return s.h >= 0 && std::isfinite(s.h) && std::isfinite(s.qx) && std::isfinite(s.qy);
}
bool validCell(const Cell& c)
{
    const auto w=c.water;
    return valid(w) && (!c.solid || (w.h==0 && w.qx==0 && w.qy==0)) &&
           std::isfinite(c.bed) && std::isfinite(c.east) && std::isfinite(c.north);
}
double speed(double q, double h, double dry) { return h > dry ? q/h : 0; }

// Hydrostatic reconstruction; normal momentum needs a separate bed correction on each side.
template<bool Y>
double face(const Cell& a, const Cell& b, State& l, State& r, double dry, double factor)
{
    const auto& u = a.water;
    const auto& v = b.water;
    if (u.h == 0 && v.h == 0) return 0;
    if (a.solid || b.solid) {
        // A solid face behaves like the outer wall, including the pressure reaction.
        (Y ? l.qy : l.qx) -= factor*pressure(u.h);
        (Y ? r.qy : r.qx) += factor*pressure(v.h);
        return 0;
    }
    const double crest = std::max(std::max(a.bed, b.bed), Y ? a.north : a.east);
    const double hl = std::max(0., u.h - (crest-a.bed));
    const double hr = std::max(0., v.h - (crest-b.bed));
    const double ul = speed(Y ? u.qy : u.qx, u.h, dry);
    const double ur = speed(Y ? v.qy : v.qx, v.h, dry);
    const double sl = std::abs(ul) + std::sqrt(g*hl);
    const double sr = std::abs(ur) + std::sqrt(g*hr);
    const double s = std::max(hl > 0 ? sl : 0., hr > 0 ? sr : 0.);
    const double al = hl == u.h ? 1 : hl/u.h;
    const double ar = hr == v.h ? 1 : hr/v.h;
    const double ql = al*(Y ? u.qy : u.qx), qr = ar*(Y ? v.qy : v.qx);
    const double tl = al*(Y ? u.qx : u.qy), tr = ar*(Y ? v.qx : v.qy);
    const double mass = (ql + qr - s*(hr-hl))/2;
    const double normal = ((ql*ul + pressure(hl)) + (qr*ur + pressure(hr)) - s*(qr-ql))/2;
    const double tangent = (tl*ul + tr*ur - s*(tr-tl))/2;
    l.h -= factor*mass;
    r.h += factor*mass;
    (Y ? l.qy : l.qx) -= factor*(normal + (pressure(u.h)-pressure(hl)));
    (Y ? r.qy : r.qx) += factor*(normal + (pressure(v.h)-pressure(hr)));
    (Y ? l.qx : l.qy) -= factor*tangent;
    (Y ? r.qx : r.qy) += factor*tangent;
    return mass;
}

// Unit-width flux into the right-hand cell, including its bed correction.
// If the sill is dry the caller applies the ordinary reflecting-wall term.
FaceFlux received(const Cell& a,const Cell& b,double dry)
{
    const double sill=std::max({a.bed,b.bed,a.east});
    if (a.solid || b.solid || (a.water.h<=sill-a.bed && b.water.h<=sill-b.bed)) return {};
    State l{},r{};
    face<false>(a,b,l,r,dry,1.);
    return {r.h,r.qx,r.qy,true};
}
}

bool Allocate(std::vector<Transfer>& jobs, const std::vector<double>& stock,
              const std::vector<double>& room)
{
    const auto ok = [](double x) { return std::isfinite(x) && x >= 0; };
    std::vector<double> out(stock.size()), in(room.size());
    for (const auto& j : jobs) {
        if (j.source >= stock.size() || j.destination >= room.size() ||
            !ok(j.requested) || !ok(stock[j.source]) || !ok(room[j.destination])) return false;
        out[j.source] += j.requested;
        if (!ok(out[j.source])) return false;
    }
    for (auto& j : jobs) {
        const auto i = j.source;
        j.accepted = j.requested * (out[i] > stock[i] ? stock[i]/out[i] : 1);
        in[j.destination] += j.accepted;
        if (!ok(in[j.destination])) return false;
    }
    for (auto& j : jobs) {
        const auto i = j.destination;
        if (in[i] > room[i]) j.accepted *= room[i]/in[i];
    }
    return true;
}

Flow::Flow(int columns, int rows, double size)
    : nx(columns), ny(rows), dx(size),
      cells(nx > 0 && ny > 0 ? static_cast<std::size_t>(nx)*ny : 0), next(cells.size()) {}

double Flow::Volume() const
{
    double sum = 0;
    for (const auto& c : cells) sum += c.water.h;
    return sum*dx*dx;
}

bool Flow::Discharges(int stride, std::vector<double>& rates) const
{
    if (stride<1 || stride>=nx || ny<1 || !(dx>0) || !std::isfinite(dx) ||
        !std::isfinite(dry) || dry<0 || cells.size()!=static_cast<std::size_t>(nx)*ny) return false;
    rates.assign((nx-1)/stride,0.);
    for (int j=0;j<ny;++j) {
        const auto row=static_cast<std::size_t>(j)*nx;
        for (std::size_t k=0;k<rates.size();++k) {
            const auto i=row+(k+1)*stride;
            const auto& a=cells[i-1];
            const auto& b=cells[i];
            if (!validCell(a) || !validCell(b)) return false;
            State l{},r{};
            rates[k]+=dx*face<false>(a,b,l,r,dry,1.);
        }
    }
    return std::all_of(rates.begin(),rates.end(),[](double q){return std::isfinite(q);});
}

bool Flow::EditTerrain(const std::vector<BedEdit>& edits, double maxReceiverDepth)
{
    if (!std::isfinite(maxReceiverDepth) || maxReceiverDepth < 0 ||
        nx <= 0 || ny <= 0 || cells.size()!=static_cast<std::size_t>(nx)*ny) return false;
    if (!std::all_of(cells.begin(),cells.end(),validCell)) return false;
    auto trial = cells;
    std::vector<bool> changed(cells.size());
    std::vector<std::size_t> displaced;
    for (const auto& e : edits) {
        if (e.cell >= cells.size() || changed[e.cell] || !std::isfinite(e.elevation)) return false;
        changed[e.cell] = true;
        trial[e.cell].bed = e.elevation;
        trial[e.cell].solid = e.solid;
        if (e.solid && cells[e.cell].water.h > 0) displaced.push_back(e.cell);
    }
    // Same cell area throughout. Work in metres of depth and use stable donor order.
    std::sort(displaced.begin(),displaced.end());
    const auto stride = static_cast<std::size_t>(nx);
    for (auto i : displaced) {
        const auto& c = cells[i];
        double remaining = c.water.h;
        const double level = c.bed + remaining;
        auto move = [&](std::size_t j, double crest) {
            auto& dst = trial[j];
            if (dst.solid || crest >= level || dst.bed >= level || remaining <= 0) return;
            const double take = std::min(remaining,std::max(0.,maxReceiverDepth-dst.water.h));
            dst.water.h += take;
            remaining -= take;
        };
        if (i%stride > 0) move(i-1,cells[i-1].east);
        if (i%stride+1 < stride) move(i+1,c.east);
        if (i >= stride) move(i-stride,cells[i-stride].north);
        if (i+stride < cells.size()) move(i+stride,c.north);
        if (remaining > 0) return false;
        trial[i].water = {};
    }
    cells.swap(trial);
    return true;
}

bool Flow::Step(double end, double minSignalSpeed)
{
    if (minSignalSpeed<0 || !std::isfinite(minSignalSpeed)) return false;
    if (!(end > time) || !std::isfinite(end) || !(dx > 0) || !std::isfinite(dx) ||
        nx <= 0 || ny <= 0 || cells.size() != next.size() ||
        cells.size() != static_cast<std::size_t>(nx)*ny || !std::isfinite(dry) || dry < 0 ||
        !std::isfinite(downstreamLevel) || !std::isfinite(roughness) || roughness < 0) return false;
    if (!sectionFlux.empty() && (sectionFlux.size()!=static_cast<std::size_t>(ny) ||
                                 section<=0 || section>=nx)) return false;
    if (!westFlux.empty()) {
        if (westFlux.size()!=static_cast<std::size_t>(ny)) return false;
        for (std::size_t j=0;j<westFlux.size();++j) {
            const auto& flux=westFlux[j];
            if (flux.active && (cells[j*nx].solid || !std::isfinite(flux.volume) ||
                                !std::isfinite(flux.normal) || !std::isfinite(flux.tangent))) return false;
        }
    }
    const bool solveWest=!westGhost.empty();
    const bool flowX=nx>1 || solveWest;
    double ax = flowX ? minSignalSpeed : 0, ay = ny>1 ? minSignalSpeed : 0;
    if (solveWest) {
        if (!westFlux.empty() || westGhost.size()!=static_cast<std::size_t>(ny)) return false;
        trialExchange.resize(ny);
        for (std::size_t j=0;j<westGhost.size();++j) {
            const auto& a=westGhost[j];
            const auto& b=cells[j*nx];
            if (!validCell(a) || !validCell(b)) return false;
            const auto& w=a.water;
            ax=std::max(ax,std::abs(speed(w.qx,w.h,dry))+std::sqrt(g*w.h));
            const auto q=received(a,b,dry);
            if (!std::isfinite(q.volume) || !std::isfinite(q.normal) || !std::isfinite(q.tangent)) return false;
            trialExchange[j]=q;
        }
    }
    const auto& inlet=solveWest?trialExchange:westFlux;
    for (std::size_t i = 0; i < cells.size(); ++i) {
        const auto& c = cells[i];
        const auto w = c.water;
        if (!validCell(c)) {
            badCell = i;
            return false;
        }
        const double wave = std::sqrt(g*w.h);
        if (flowX) ax = std::max(ax, std::abs(speed(w.qx,w.h,dry))+wave);
        if (ny > 1) ay = std::max(ay, std::abs(speed(w.qy,w.h,dry))+wave);
    }
    if (openEast) {
        for (int row = 0; row < ny; ++row) {
            const double h = std::max(0., downstreamLevel-cells[(row+1)*nx-1].bed);
            ax = std::max(ax,std::sqrt(g*h));
        }
    }
    for (const auto& f : sources) {
        if (!(f.end > f.begin) || !std::isfinite(f.begin) || !std::isfinite(f.end) ||
            !std::isfinite(f.first) || !std::isfinite(f.last) || f.first < 0 || f.last < 0 ||
            (f.cell >= 0 && (static_cast<std::size_t>(f.cell) >= cells.size() || cells[f.cell].solid))) return false;
        if (f.begin > time) end = std::min(end, f.begin);
        if (f.end > time) end = std::min(end, f.end);
        if (f.begin <= time && time < f.end) end = std::min(end, time+0.1);
    }
    const double cfl = !flowX || ny == 1 ? 0.45 : 0.4;
    double dt = end-time;
    if (ax+ay > 0) dt = std::min(dt, cfl*dx/(ax+ay));
    for (int attempt = 0; attempt < 12; ++attempt, dt *= 0.5) {
        if (!(time+dt > time)) return false;
        const double k = dt/dx;
        double exit = 0, incoming = 0, flow = 0;
        ++evaluations;
        for (std::size_t i = 0; i < cells.size(); ++i) next[i] = cells[i].water;
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const auto i = static_cast<std::size_t>(y)*nx+x;
                const auto& c = cells[i];
                auto& n = next[i];
                const auto p = pressure(c.water.h);
                if (x == 0) {
                    if (inlet.empty() || !inlet[y].active) n.qx += k*p;
                    else {
                        const auto& flux=inlet[y];
                        n.h += k*flux.volume;
                        n.qx += k*flux.normal;
                        n.qy += k*flux.tangent;
                        if (flux.volume<0) exit -= flux.volume*dx*dt;
                        else incoming += flux.volume*dx*dt;
                    }
                }
                if (y == 0) n.qy += k*p;
                if (x+1 < nx) {
                    const double q = face<false>(c,cells[i+1],n,next[i+1],dry,k);
                    if (x+1 == section) flow += q*dx*dt;
                } else if (openEast && !c.solid) {
                    Cell downstream;
                    downstream.bed = c.bed;
                    State unused;
                    downstream.water.h = std::max(0., downstreamLevel-c.bed);
                    const double amount = face<false>(c,downstream,n,unused,dry,k)*dx*dt;
                    if (amount < 0) incoming -= amount;
                    else exit += amount;
                } else n.qx -= k*p;
                if (y+1 < ny) face<true>(c,cells[i+nx],n,next[i+nx],dry,k);
                else n.qy -= k*p;
            }
        }
        for (const auto& f : sources) {
            if (time < f.begin || time >= f.end) continue;
            const double a = (time-f.begin+dt*0.5)/(f.end-f.begin);
            const double amount = (f.first + (f.last-f.first)*a)*dt;
            if (f.cell < 0) {
                std::size_t exposed = 0;
                for (std::size_t i=0; i<next.size(); ++i) if (!cells[i].solid) {
                    next[i].h += amount;
                    ++exposed;
                }
                incoming += amount*dx*dx*static_cast<double>(exposed);
            } else {
                next[f.cell].h += amount/(dx*dx);
                incoming += amount;
            }
        }
        bool repeat = false;
        for (std::size_t i = 0; i < next.size(); ++i) {
            auto& w = next[i];
            if (w.h <= dry) w.qx = w.qy = 0;
            else if (roughness > 0) {
                const double v = std::sqrt(w.qx*w.qx+w.qy*w.qy)/w.h;
                const double b = 1 + dt*g*roughness*roughness*v/std::pow(w.h,4./3);
                w.qx /= b;
                w.qy /= b;
            }
            if (!valid(w)) {
                badCell = i;
                if (!std::isfinite(w.h) || w.h >= 0) return false;
                repeat = true;
                break;
            }
        }
        if (repeat) { ++retries; continue; }
        // Re-evaluate only the monitored faces, before overwriting the old
        // state. Failed positivity retries must never publish a flux.
        for (std::size_t j=0;j<sectionFlux.size();++j) {
            const auto i=j*nx+section;
            const auto& a=cells[i-1];
            const auto& b=cells[i];
            sectionFlux[j]=received(a,b,dry);
        }
        if (westGhost.empty()) exchange.clear();
        else exchange.swap(trialExchange);
        lastDt=dt;
        for (std::size_t i = 0; i < next.size(); ++i) cells[i].water = next[i];
        added += incoming;
        lost += exit;
        crossed += flow;
        time = dt == end-time ? end : time+dt;
        ++steps;
        return true;
    }
    return false;
}

bool Flow::Advance(double end)
{
    if (!std::isfinite(end) || end < time) return false;
    while (time < end) if (!Step(end)) return false;
    return true;
}
}
