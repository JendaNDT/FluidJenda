#pragma once
#include "Bypass.h"
#include <istream>
#include <sstream>

namespace Wave
{
using FluidJenda::Flow;
using FluidJenda::FaceFlux;
constexpr int West=36, Width=Lab::Valley::Width-West, Height=Lab::Valley::Height;
constexpr int Rows=Height*4;

// Spatially constant on each original 25 cm patch. The fine grid splits
// the patch into four copies. The reservoir is outside this domain.
inline bool channel(Flow& f,int res)
{
    if ((res!=4 && res!=8) || f.nx!=Width*res || f.ny!=Height*res || f.dx!=1./res) return false;
    f.roughness=.024;
    f.dry=1.e-6;
    f.openEast=true;
    const int factor=res/4;
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i)
        f.cells[j*f.nx+i].bed=Lab::RiverBed(West+(i/factor+.5)*.25,(j/factor+.5)*.25);
    return true;
}

template<class... Values>
bool row(std::istream& in,Values&... fields)
{
    std::string line;
    if (!std::getline(in,line)) return false;
    std::istringstream input(line);
    auto field=[&](auto& value) {
        if (!(input>>value)) return false;
        input>>std::ws;
        return true;
    };
    bool first=true;
    auto read=[&](auto& value) {
        if (!first && input.get()!=',') return false;
        first=false;
        return field(value);
    };
    return (read(fields) && ...) && input.eof();
}

struct Interval {
    int index=0;
    double end=0,dt=0,net=0,lost=0;
    std::array<FaceFlux,Rows> rates{};

    bool read(std::istream& steps,std::istream& faces,int expected,double start)
    {
        int count=0;
        if (!row(steps,index,end,dt,count,net,lost) || index!=expected ||
            !(end>start && dt>0 && std::abs((end-start)-dt)<1e-12) ||
            !(net>=0 && lost>=0 && lost<=net) || count<0 || count>48) return false;
        int previous=-1;
        rates.fill({});
        for (int i=0;i<count;++i) {
            int step,j;
            FaceFlux q;
            if (!row(faces,step,j,q.volume,q.normal,q.tangent) || step!=index ||
                j<=previous || j<26*4 || j>=38*4 || !std::isfinite(q.volume) ||
                !std::isfinite(q.normal) || !std::isfinite(q.tangent)) return false;
            q.active=true;
            rates[j]=q;
            previous=j;
        }
        return true;
    }

    // Rates are per unit width. Each fine face has half the width, so it
    // receives half of the integrated volume and impulse, not half the rate.
    void impose(Flow& f) const
    {
        const int factor=f.ny/Rows;
        f.westFlux.resize(f.ny);
        for (int j=0;j<f.ny;++j) f.westFlux[j]=rates[j/factor];
    }
};

struct Totals {
    double water=0,x=0,y=0;
    void add(const FaceFlux& q,double scale)
    {
        if (!q.active) return;
        water+=q.volume*scale;
        x+=q.normal*scale;
        y+=q.tangent*scale;
    }
};

// Check each original lane and time interval separately. Opposite
// transverse impulses or errors in different lanes must not cancel.
struct Audit {
    std::array<Totals,Rows> lanes{};
    Totals actual{},errors{};
    void accept(const Flow& f)
    {
        const int factor=f.ny/Rows;
        for (int j=0;j<f.ny;++j) {
            lanes[j/factor].add(f.westFlux[j],f.dx*f.lastDt);
            actual.add(f.westFlux[j],f.dx*f.lastDt);
        }
    }
    bool check(const Interval& source)
    {
        for (int j=0;j<Rows;++j) {
            Totals target;
            target.add(source.rates[j],.25*source.dt);
            errors.water+=std::abs(lanes[j].water-target.water);
            errors.x+=std::abs(lanes[j].x-target.x);
            errors.y+=std::abs(lanes[j].y-target.y);
            lanes[j]={};
        }
        return errors.water<1e-7 && errors.x<1e-7 && errors.y<1e-7 &&
               std::abs(actual.water-source.net)<1e-7;
    }
};
}
