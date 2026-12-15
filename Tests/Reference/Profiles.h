#pragma once
#include "WaveReplay.h"
#include <ostream>

namespace Wave
{
// One profile every metre. Within each metre use the westernmost 25 cm
// for the wetted area and all three patches. Locate the channel axis on
// the shared bed, so changing resolution never moves a sampling patch.
struct Profiles {
    const int res,west,width,offset;
    std::vector<int> axis;
    std::vector<double> crossed;
    std::vector<double> rates;

    // The grid may extend upstream of the first measured metre.
    explicit Profiles(int resolution,int origin=West) : Profiles(resolution,origin,origin) {}
    Profiles(int resolution,int origin,int gridStart) :
        res(resolution),west(origin),
        width(validWest(origin) && gridStart>=0 && gridStart<=origin?Lab::Valley::Width-origin:0),
        offset(width?origin-gridStart:0),axis(width),crossed(width?width-1:0)
    {
        for (int m=0;m<width;++m) {
            const double x=west+m+.125;
            for (int j=1;j<Rows;++j)
                if (Lab::RiverBed(x,(j+.5)*.25)<Lab::RiverBed(x,(axis[m]+.5)*.25)) axis[m]=j;
        }
    }

    bool sample(const Flow& f)
    {
        return (res==4 || res==8) && width>0 && f.nx==(offset+width)*res && f.ny==Height*res &&
               f.dx==1./res && f.Discharges(res,rates);
    }

    bool accept(double dt)
    {
        if (rates.size()!=crossed.size()+offset || !(dt>0) || !std::isfinite(dt)) return false;
        for (std::size_t k=0;k<crossed.size();++k) crossed[k]+=rates[offset+k]*dt;
        rates.clear();
        return true;
    }

    bool snapshot(const Flow& f,int tick,double incoming,std::ostream& out,double reverse=0) const
    {
        if ((res!=4 && res!=8) || width==0 || f.nx!=(offset+width)*res || f.ny!=Height*res ||
            f.dx!=1./res || f.time!=tick*.1 || f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny)
            return false;
        const int n=res/4;
        for (int m=0;m<width;++m) {
            double volume=0,area=0;
            std::array<double,Rows> patch{};
            for (int j=0;j<f.ny;++j) for (int i=0;i<res;++i) {
                const double h=f.cells[j*f.nx+(offset+m)*res+i].water.h;
                volume+=h*f.dx*f.dx;
                if (i<n) {
                    area+=h*f.dx/n;
                    patch[j/n]+=h/(n*n);
                }
            }
            const double outgoing=m+1==width?f.lost-reverse:crossed[m];
            const int a=axis[m];
            if (a<14 || a+14>=Rows || !(std::abs(volume+outgoing-incoming)<1e-7)) return false;
            out << tick << ',' << west+m << ',' << (a+.5)*.25 << ',' << incoming << ','
                << outgoing << ',' << volume << ',' << area << ',' << patch[a-14] << ','
                << patch[a] << ',' << patch[a+14] << '\n';
            incoming=outgoing;
        }
        return out.good();
    }
};
}
