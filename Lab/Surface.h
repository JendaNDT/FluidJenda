#pragma once
#include "FluidJenda/FluidMaterial.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Lab
{
// Synthetic calibration rig, SI units. The coefficients below are gameplay
// hypotheses, not measured tyre, vehicle or soil parameters.
struct Footprint {
    bool contact;
    double load,area,slip; // N, m², metres of relative tread travel
};

struct Soil {
    double compaction=0,displaced=0,elastic=0;
    double Permanent() const { return compaction+displaced; }
    double Support() const { return -Permanent()-elastic; }
};
struct Ruts {
    static constexpr int Count=200;
    static constexpr double Pitch=.05, Width=.25, Bedrock=.08;
    using Track=std::array<Soil,Count>;
    std::array<Track,2> tracks{};
    std::array<double,2> water{}; // m³, never pooled until connected
    double overflow=0;
    std::uint64_t revision=0;

    // Volume below a specified water surface. The outer lip is at z=0.
    double Volume(int side,double level=0) const {
        double depth=0;
        for (const auto& cell:tracks[side]) depth+=std::max(0.,level-cell.Support());
        return depth*Width*Pitch;
    }
    double BankVolume(int side) const {
        double sum=0;
        for (const auto& cell:tracks[side]) sum+=cell.displaced;
        return sum*Width*Pitch;
    }
    double Level(int side) const {
        double low=-Bedrock,high=0;
        for (int i=0;i<55;++i) {
            const double mid=.5*(low+high);
            if (Volume(side,mid)<water[side]) low=mid;
            else high=mid;
        }
        return high;
    }
    void Spill(int side) {
        const double excess=std::max(0.,water[side]-Volume(side));
        water[side]-=excess;
        overflow+=excess;
    }
    bool Fill(int side,double amount) {
        if (side<0 || side>1 || !std::isfinite(amount) || amount<0 ||
            !std::isfinite(water[side]+amount+overflow)) return false;
        water[side]+=amount;
        Spill(side);
        ++revision;
        return true;
    }
    // Instantaneous equilibrium through a negligible-volume bottom link.
    // The test fixture has two individually connected, longitudinal tracks.
    void Equalize() {
        double low=-Bedrock,high=0;
        const double total=water[0]+water[1];
        for (int i=0;i<55;++i) {
            const double mid=.5*(low+high);
            if (Volume(0,mid)+Volume(1,mid)<total) low=mid;
            else high=mid;
        }
        water[0]=std::min(total,Volume(0,high));
        water[1]=total-water[0];
        ++revision;
    }
    // Continuous swept patch, including stationary wheelspin. Commit the
    // support, displaced volume and water capacity as a single revision.
    bool Pass(int side,double from,double to,Footprint patch,double moisture) {
        if (side<0 || side>1 || !(from>=0 && from<=10 && to>=0 && to<=10) ||
            !(moisture>=0 && moisture<=1)) return false;
        if (!patch.contact) return true;
        if (!(patch.area>0 && patch.load>=0) || !std::isfinite(patch.area) ||
            !std::isfinite(patch.slip) || !std::isfinite(patch.load/patch.area)) return false;
        const double stress=patch.load/patch.area;
        const double yield=150000.-110000.*moisture;
        const double strain=std::clamp((stress-yield)/200000.,0.,1.);
        const double length=patch.area/Width;
        const double start=std::min(from,to)-.5*length,end=std::max(from,to)+.5*length;
        for (int i=0;i<Count;++i) {
            auto& cell=tracks[side][i];
            cell.elastic=0;
            const double x=(i+.5)*Pitch;
            if (x<start || x>end) continue;
            const double room=std::max(0.,Bedrock-cell.Permanent());
            const double plastic=std::min(room,strain*.012*(1.+std::min(1.,std::abs(patch.slip))));
            cell.compaction+=plastic*.6;
            cell.displaced+=plastic*.4;
            if (std::abs(x-to)<=.5*length)
                cell.elastic=std::min(room-plastic,.005*std::min(1.,stress/200000.));
        }
        Spill(side);
        ++revision;
        return true;
    }
    void Unload(int side) {
        for (auto& cell:tracks[side]) cell.elastic=0;
        Spill(side);
        ++revision;
    }
};

struct Snow {
    // All stocks are kg per unit horizontal area, including ploughed banks
    // normalised to the original footprint.
    double powder=0,bank=0,ice=0,liquid=0,density=150;
    enum Phase { Stable, Thaw, Freeze } phase=Stable;
    double Height() const { return powder/density+ice/917.; }
    double Total() const { return powder+bank+ice+liquid; }
    bool Compress(double rho,double ploughFraction) {
        if (!(rho>=density && rho<=917 && ploughFraction>=0 && ploughFraction<=1)) return false;
        const double moved=powder*ploughFraction;
        bank+=moved; powder-=moved; density=rho;
        return true;
    }
    bool Advance(double temperature,double seconds) {
        if (!std::isfinite(temperature) || !std::isfinite(seconds) || seconds<0) return false;
        if (temperature>=1) phase=Thaw;
        else if (temperature<=-1) phase=Freeze;
        else if ((phase==Thaw && temperature<=.25) || (phase==Freeze && temperature>=-.25)) phase=Stable;
        const double capacity=.001*seconds*std::abs(temperature);
        if (phase==Thaw) {
            double left=capacity;
            for (double* stock:{&powder,&bank,&ice}) {
                const double amount=std::min(*stock,left);
                liquid+=amount; *stock-=amount; left-=amount;
            }
        } else if (phase==Freeze) {
            const double amount=std::min(liquid,capacity);
            liquid-=amount; ice+=amount;
        }
        return true;
    }
};

struct WaterForces { double buoyancy,dragX,dragY; };
inline WaterForces BodyForces(double displacement,double dragArea,double relativeX,double relativeY,
                              FluidJenda::FluidMaterial material={})
{
    // Relative velocity is current minus body velocity. Cd is folded into area.
    const double factor=.5*material.DensityKgM3()*dragArea*std::hypot(relativeX,relativeY);
    return {material.SpecificWeightNPerM3()*displacement,factor*relativeX,factor*relativeY};
}
}
