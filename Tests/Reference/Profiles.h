#pragma once
#include "WaveReplay.h"
#include <ostream>

namespace Wave
{
// One profile every metre. Within each metre use the westernmost 25 cm
// for the wetted area and all three patches. Locate the channel axis on
// the shared bed, so changing resolution never moves a sampling patch.
struct Profiles {
    int res;
    std::array<int,Width> axis{};
    std::array<double,Width-1> crossed{};
    std::vector<double> rates;

    explicit Profiles(int resolution) : res(resolution)
    {
        for (int m=0;m<Width;++m) {
            const double x=West+m+.125;
            for (int j=1;j<Rows;++j)
                if (Lab::RiverBed(x,(j+.5)*.25)<Lab::RiverBed(x,(axis[m]+.5)*.25)) axis[m]=j;
        }
    }

    bool sample(const Flow& f)
    {
        return (res==4 || res==8) && f.nx==Width*res && f.ny==Height*res &&
               f.dx==1./res && f.Discharges(res,rates);
    }

    bool accept(double dt)
    {
        if (rates.size()!=crossed.size() || !(dt>0) || !std::isfinite(dt)) return false;
        for (std::size_t k=0;k<crossed.size();++k) crossed[k]+=rates[k]*dt;
        rates.clear();
        return true;
    }

    bool snapshot(const Flow& f,int tick,double incoming,std::ostream& out) const
    {
        if ((res!=4 && res!=8) || f.nx!=Width*res || f.ny!=Height*res ||
            f.dx!=1./res || f.time!=tick*.1 || f.cells.size()!=static_cast<std::size_t>(f.nx)*f.ny)
            return false;
        const int n=res/4;
        for (int m=0;m<Width;++m) {
            double volume=0,area=0;
            std::array<double,Rows> patch{};
            for (int j=0;j<f.ny;++j) for (int i=0;i<res;++i) {
                const double h=f.cells[j*f.nx+m*res+i].water.h;
                volume+=h*f.dx*f.dx;
                if (i<n) {
                    area+=h*f.dx/n;
                    patch[j/n]+=h/(n*n);
                }
            }
            const double outgoing=m+1==Width?f.lost:crossed[m];
            const int a=axis[m];
            if (a<14 || a+14>=Rows || !(std::abs(volume+outgoing-incoming)<1e-7)) return false;
            out << tick << ',' << West+m << ',' << (a+.5)*.25 << ',' << incoming << ','
                << outgoing << ',' << volume << ',' << area << ',' << patch[a-14] << ','
                << patch[a] << ',' << patch[a+14] << '\n';
            incoming=outgoing;
        }
        return out.good();
    }
};
}
