#include "Valley.h"
#include <algorithm>
#include <cmath>

namespace Lab
{
void Closure::Update(double depth, double limit, double time)
{
    if (depth >= limit) closed=true;
    if (!closed || depth >= limit-.03) clearFrom=-1;
    else if (clearFrom<0) clearFrom=time;
    else if (time-clearFrom >= 2.-1e-10) { closed=false; clearFrom=-1; }
}

// The preview uses 1 m cells, the full valley uses 0.5 m cells. World extents are identical.
Valley::Valley(int resolution)
    : field(resolution==2?256:128, resolution==2?128:64, resolution==2?.5:1.)
{
    auto& f=field;
    f.roughness=.024;
    f.dry=1.e-6;
    f.openEast=true;
    f.section=static_cast<int>(36/f.dx);
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i) {
        const double x=(i+.5)*f.dx, y=(j+.5)*f.dx;
        auto& c=f.cells[j*f.nx+i];
        if (x<36) {
            const double radius=std::hypot((x-19)/22,(y-32-2*std::sin(x*.18))/25);
            c.bed=std::max(0.,(radius-.55)*6.);
            // Level sill leading to the dam.
            if (x>20) c.bed=std::min(c.bed,std::max(0.,std::abs(y-32)-6.)*.55);
            c.water.h=std::max(0.,2.4-c.bed);
            if (i==f.section-1) c.east=3.0;
        } else {
            const double along=x-36;
            const double offset=std::abs(y-32-7*std::sin(along*.084));
            const double bank=std::max(0.,offset-3.5);
            c.bed=-.018*along+.010*offset+.11*bank+.025*bank*bank;
        }
    }
    initial=f.Volume();
    Measure();
}

void Valley::Open(double fraction)
{
    if (breachStart<0 && std::isfinite(fraction)) gate=std::clamp(fraction,0.,1.);
}

void Valley::Breach()
{
    if (breachStart<0) {
        gate=0;
        breachStart=field.time;
    }
}

void Valley::Measure()
{
    const auto& f=field;
    auto depth=[&](double x,double y) {
        return f.cells[static_cast<int>(y/f.dx)*f.nx+static_cast<int>(x/f.dx)].water.h;
    };
    gaugeA=depth(19,32);
    ford=bypass=0;
    // Two wheel tracks across each road. The bypass runs over a raised deck.
    for (double y=6.;y<58;y+=f.dx) for (double offset:{-.8,.8}) {
        ford=std::max(ford,depth(65+offset,y));
        bypass=std::max(bypass,depth(102+offset,y)-.65);
    }
    for (int p=0;p<2;++p) {
        const double limit=p==0?.20:.30;
        routes[p][0].Update(ford,limit,f.time);
        routes[p][1].Update(bypass,limit,f.time);
    }
}

bool Valley::Tick()
{
    auto& f=field;
    const double end=(tick+1)*.1;
    const double before=f.crossed;
    while (f.time<end) {
        const double old=f.time;
        if (breachStart>=0) {
            const double progress=std::min(1.,(old-breachStart)/4);
            for (int j=0;j<f.ny;++j) {
                auto& left=f.cells[j*f.nx+f.section-1];
                if (std::abs((j+.5)*f.dx-32)<=1+5*progress) left.east=3.*(1-progress);
            }
        }
        if (!f.Step(end)) return false;
        // A separate submerged outlet under an intact dam. It closes before the breach.
        // Transfer water and remove donor momentum; no imposed jet speed.
        if (gate>0) for (int j=0;j<f.ny;++j) {
            if (std::abs((j+.5)*f.dx-32)>3) continue;
            const auto idx=j*f.nx+f.section-1;
            const auto& l=f.cells[idx];
            const auto& r=f.cells[idx+1];
            const double head=(l.bed+l.water.h)-(r.bed+r.water.h);
            const int src=head>=0?idx:idx+1, dst=head>=0?idx+1:idx;
            auto& a=f.cells[src].water;
            auto& b=f.cells[dst].water;
            if (a.h<=0) continue;
            const double aperture=std::min(gate*.85,a.h);
            const double q=.62*aperture*f.dx*std::sqrt(2*9.81*std::abs(head));
            const double h=std::min(a.h,q*(f.time-old)/(f.dx*f.dx));
            const double keep=(a.h-h)/a.h;
            a.h-=h;
            a.qx*=keep;
            a.qy*=keep;
            b.h+=h;
            f.crossed+=(head>=0?1:-1)*h*f.dx*f.dx;
        }
    }
    ++tick;
    discharge=(f.crossed-before)/.1;
    Measure();
    return true;
}
}
