#include "FluidJenda/Flow.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda
{
namespace
{
constexpr double g = 9.81;
double minmod(double a, double b)
{
    if (a*b <= 0) return 0;
    return std::copysign(0.5*std::min(std::abs(a),std::abs(b)),a);
}
double velocity(State a) { return a.h > 1e-10 ? a.qx/a.h : 0; }

double slopes(const std::vector<State>& u, std::vector<State>& delta)
{
    double fastest = 0;
    double leftH = 0, leftV = 0;
    State previous{0, g*u.front().h*u.front().h/2, 0};
    for (std::size_t i = 0; i < u.size(); ++i) {
        const double h = u[i].h, v = velocity(u[i]);
        fastest = std::max(fastest, std::abs(v)+std::sqrt(g*h));
        double dh = 0, dv = 0;
        if (i > 0 && i+1 < u.size()) {
            dh = minmod(h-u[i-1].h, u[i+1].h-h);
            dv = minmod(v-velocity(u[i-1]), velocity(u[i+1])-v);
        }
        if (i > 0) {
            const double hr = h-dh, vr = v-dv;
            const double a = std::max(std::abs(leftV)+std::sqrt(g*leftH),std::abs(vr)+std::sqrt(g*hr));
            fastest = std::max(fastest,a);
            const double ql = leftH*leftV, qr = hr*vr;
            const State flux{(ql+qr-a*(hr-leftH))/2,
                ((ql*leftV+g*leftH*leftH/2)+(qr*vr+g*hr*hr/2)-a*(qr-ql))/2,0};
            delta[i-1] = {flux.h-previous.h,flux.qx-previous.qx,0};
            previous = flux;
        }
        leftH = h+dh;
        leftV = v+dv;
    }
    delta.back() = {-previous.h,g*u.back().h*u.back().h/2-previous.qx,0};
    return fastest;
}
}

bool Flow::StepMuscl(double end)
{
    if (ny != 1 || nx < 2 || dx <= 0 || !std::isfinite(dx) || !(end > time) ||
        !std::isfinite(end) || cells.size()!=static_cast<std::size_t>(nx) || openEast ||
        roughness != 0 || !sources.empty() || section != -1 ||
        !westFlux.empty() || !westGhost.empty() || !sectionFlux.empty()) return false;
    std::vector<State> u(nx), f(nx), f2(nx);
    for (int i=0; i<nx; ++i) {
        u[i] = cells[i].water;
        if (cells[i].solid || !cells[i].Valid() || u[i].qy != 0 || cells[i].bed != 0 || cells[i].east > 0) {
            badCell=i;
            return false;
        }
    }
    const double a = slopes(u,f);
    ++evaluations;
    double dt = a > 0 ? std::min(end-time,0.98*0.45*dx/a) : end-time;
    for (int attempt=0; attempt<12; ++attempt) {
        if (!(time+dt > time)) return false;
        for (int i=0; i<nx; ++i) {
            next[i] = {u[i].h-dt/dx*f[i].h,u[i].qx-dt/dx*f[i].qx,0};
            if (!next[i].Valid()) {badCell=i;return false;}
        }
        const double a2 = slopes(next,f2);
        ++evaluations;
        if (dt*a2/dx > 0.45*(1+1e-12)) {
            ++retries;
            dt = 0.99*0.45*dx/a2;
            continue;
        }
        for (int i=0; i<nx; ++i) {
            const State w{next[i].h-dt/dx*f2[i].h,next[i].qx-dt/dx*f2[i].qx,0};
            if (!w.Valid()) {badCell=i;return false;}
            next[i] = {(u[i].h+w.h)/2,(u[i].qx+w.qx)/2,0};
            if (!next[i].Valid()) {badCell=i;return false;}
        }
        for (int i=0; i<nx; ++i) cells[i].water = next[i];
        lastDt = dt;
        time = dt == end-time ? end : time+dt;
        ++steps;
        return true;
    }
    return false;
}
}
