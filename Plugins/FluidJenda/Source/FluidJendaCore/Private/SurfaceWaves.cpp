#include "FluidJenda/SurfaceWaves.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
namespace {
constexpr double pi=3.141592653589793, gravity=9.81;
bool validPool(const WavePool& p)
{
    return p.length>=1.e-6 && p.width>=1.e-6 && p.depth>=1.e-6 &&
           std::isfinite(p.length+p.width+p.depth+p.tension) && p.tension>=0 &&
           p.modesX>=1 && p.modesX<=512 && p.modesY>=1 && p.modesY<=512 &&
           (p.modesX>1 || p.modesY>1);
}
double weight(int n) { return n ? .5 : 1.; }
}
double SurfaceWaves::Frequency(double k,const WavePool& p)
{
    if (!validPool(p) || !(k>0 && std::isfinite(k))) return 0;
    return std::sqrt((gravity+p.tension*k*k/p.fluid.DensityKgM3())*k*std::tanh(k*p.depth));
}
bool SurfaceWaves::Reset(const WavePool& p)
{
    if (!validPool(p)) return false;
    std::vector<Mode> init(p.modesX*p.modesY);
    for (int j=0;j<p.modesY;++j) for (int i=0;i<p.modesX;++i) {
        if (!i && !j) continue; // omit the uniform displacement
        const double k=std::hypot(i*pi/p.length,j*pi/p.width);
        auto& m=init[j*p.modesX+i];
        m.transfer=k*std::tanh(k*p.depth);
        m.stiffness=gravity+p.tension*k*k/p.fluid.DensityKgM3();
        m.damping=2*p.fluid.KinematicViscosityM2s()*k*k;
        if (!(m.transfer>0 && std::isfinite(m.transfer*m.stiffness+m.damping*m.damping))) return false;
    }
    elapsed=0;
    config=p;
    modes.swap(init);
    return true;
}
bool SurfaceWaves::Contains(double x,double y) const
{
    return !modes.empty() && x>=0 && y>=0 && x<=config.length && y<=config.width;
}
bool SurfaceWaves::AddMode(int i,int j,double z,double v)
{
    if (modes.empty() || i<0 || j<0 || i>=config.modesX || j>=config.modesY || (!i && !j)) return false;
    auto& m=modes[j*config.modesX+i];
    if (!std::isfinite(m.height+z) || !std::isfinite(m.speed+v)) return false;
    m.height+=z;
    m.speed+=v;
    return true;
}
bool SurfaceWaves::Impact(double x,double y,double radius,double impulse)
{
    if (!Contains(x,y) || !(radius>0 && std::isfinite(radius) && std::isfinite(impulse))) return false;
    const auto& p=config;
    const double scale=-impulse/(p.fluid.DensityKgM3()*p.length*p.width);
    auto next=modes;
    for (int j=0;j<p.modesY;++j) for (int i=0;i<p.modesX;++i) {
        if (!i && !j) continue;
        auto& m=next[j*p.modesX+i];
        const double a=i*pi/p.length,b=j*pi/p.width;
        const double filter=std::exp(-.5*(a*a+b*b)*radius*radius);
        m.speed+=scale*m.transfer*filter*std::cos(a*x)*std::cos(b*y)/(weight(i)*weight(j));
        if (!std::isfinite(m.speed)) return false;
    }
    modes.swap(next);
    return true;
}
bool SurfaceWaves::Advance(double dt)
{
    if (modes.empty() || !(dt>=0 && std::isfinite(elapsed+dt))) return false;
    if (!dt) return true;
    auto next=modes;
    for (auto& m:next) {
        if (m.height==0 && m.speed==0) continue;
        const double w2=m.transfer*m.stiffness,b=m.damping,d=w2-b*b;
        // Exact propagator for z'' + 2 b z' + w^2 z = 0. Use the two
        // negative roots directly in the overdamped case (no cosh overflow).
        const double f=std::sqrt(std::abs(d));
        double c,s;
        if (f*dt<1.e-6) {
            const double e=std::exp(-b*dt),u=d*dt*dt;
            c=e*(1-u*.5);
            s=e*dt*(1-u/6);
        } else if (d>0) {
            const double e=std::exp(-b*dt);
            c=e*std::cos(f*dt);
            s=e*std::sin(f*dt)/f;
        } else {
            const double a=std::exp(-w2/(b+f)*dt),fast=std::exp(-(b+f)*dt);
            c=(a+fast)*.5;
            s=(a-fast)*.5/f;
        }
        const double old=m.height;
        m.height=(c+b*s)*old+s*m.speed;
        m.speed=(c-b*s)*m.speed-w2*s*old;
        if (!std::isfinite(m.height) || !std::isfinite(m.speed)) return false;
    }
    elapsed+=dt;
    modes.swap(next);
    return true;
}
double SurfaceWaves::AmplitudeBound() const
{
    double bound=0;
    for (std::size_t n=1;n<modes.size();++n) {
        const auto& m=modes[n];
        bound+=std::hypot(m.height,m.speed/std::sqrt(m.transfer*m.stiffness));
    }
    return bound;
}
double SurfaceWaves::EnergyJ() const
{
    const auto& p=config;
    double sum=0;
    for (std::size_t n=1;n<modes.size();++n) {
        const auto& m=modes[n];
        sum+=weight(int(n)%p.modesX)*weight(int(n)/p.modesX)*
             (m.stiffness*m.height*m.height+m.speed*m.speed/m.transfer);
    }
    return .5*p.fluid.DensityKgM3()*p.length*p.width*sum;
}
bool SurfaceWaves::Sample(double x,double y,WaveSample& out) const
{
    if (!Contains(x,y)) return false;
    const auto& p=config;
    WaveSample r;
    for (int j=0;j<p.modesY;++j) {
        const double b=j*pi/p.width,cy=std::cos(b*y),dy=-b*std::sin(b*y);
        for (int i=0;i<p.modesX;++i) {
            const auto& m=modes[j*p.modesX+i];
            const double a=i*pi/p.length,cx=std::cos(a*x);
            r.elevation+=m.height*cx*cy;
            r.verticalSpeed+=m.speed*cx*cy;
            r.slopeX-=m.height*a*std::sin(a*x)*cy;
            r.slopeY+=m.height*cx*dy;
        }
    }
    out=r;
    return true;
}
bool SurfaceWaves::Heights(int nx,int ny,std::vector<double>& out) const
{
    const auto& p=config;
    if (modes.empty() || nx<p.modesX || ny<p.modesY || nx>4096 || ny>4096) return false;
    std::vector<double> basis(nx*p.modesX),rows(nx*p.modesY);
    for (int i=0;i<p.modesX;++i) for (int x=0;x<nx;++x)
        basis[i*nx+x]=std::cos(pi*(x+.5)*i/nx);
    for (int j=0;j<p.modesY;++j) for (int i=0;i<p.modesX;++i) {
        const double z=modes[j*p.modesX+i].height;
        if (z!=0) for (int x=0;x<nx;++x) rows[j*nx+x]+=z*basis[i*nx+x];
    }
    out.assign(nx*ny,0.);
    for (int y=0;y<ny;++y) for (int j=0;j<p.modesY;++j) {
        const double cy=std::cos(pi*(y+.5)*j/ny);
        for (int x=0;x<nx;++x) out[y*nx+x]+=cy*rows[j*nx+x];
    }
    return true;
}
}
