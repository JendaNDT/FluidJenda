#pragma once
#include "FluidJenda/FluidMaterial.h"
#include <vector>

namespace FluidJenda {

// Linear perturbations around a still, rectangular pool of constant depth.
// All inputs in SI. Do not book the wave displacement as a second water source.
struct WavePool {
    double length=.3, width=.2, depth=.05;
    int modesX=48, modesY=32;
    FluidMaterial fluid{};
    double tension=.072; // N/m
};

struct WaveSample {
    double elevation=0, verticalSpeed=0, slopeX=0, slopeY=0;
};

// Cell-centred cosine expansion, zero normal velocity at the walls.
// Each non-constant mode is an independent damped oscillator.
class FLUIDJENDACORE_API SurfaceWaves {
public:
    bool Reset(const WavePool& pool);
    bool AddMode(int mx,int my,double elevation,double verticalSpeed);
    // Downward normal pressure impulse integrated over area (N s), Gaussian
    // standard deviation radius (m), reflected about the walls.
    bool Impact(double x,double y,double radius,double impulse);
    bool Advance(double seconds);
    bool Sample(double x,double y,WaveSample& out) const;
    bool Heights(int nx,int ny,std::vector<double>& out) const;
    double EnergyJ() const;
    const WavePool& Pool() const { return config; }
    bool Ready() const { return !modes.empty(); }
    double Time() const { return elapsed; }
    // Conservative peak envelope, including stored kinetic energy.
    double AmplitudeBound() const;
    // Undamped angular frequency (rad/s), wavelength 2*pi/k.
    static double Frequency(double k,const WavePool& pool);
private:
    friend class RegionCodec;
    friend class Region;
    friend class BodyTank;
    struct Mode {
        double transfer=0, stiffness=0, damping=0;
        double height=0, speed=0;
    };
    double elapsed=0;
    WavePool config;
    std::vector<Mode> modes;
    bool Contains(double x,double y) const;
};
}
