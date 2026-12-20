#pragma once
#include "FluidJenda/Volume3D.h"

namespace FluidJenda {

class VolumeTransport final : private VolumeTransfers {
    struct Slot {
        std::size_t prev[3], next[3];
        VolumeFace* face[3]; // negative face of this cell
        double flux[3];      // signed volume in cell units
        double fill, speed, deposit;
    };
    friend class MacGrid;
    MacGrid& grid;
    const VolumeConfig& c;
    const std::size_t n;
    const bool periodic;
    std::unique_ptr<Slot[]> slots;
    std::unique_ptr<unsigned char[]> revisit;
    double initial=0;
    bool unobstructed=true;
    bool uniform(Point3& velocity);
    StepResult remap(double duration,double longest,const VolumeMotion& motion,bool& used);
    StepResult storeFill(bool rigid=false);
    StepResult sweep(double dt,int axis,const VolumeMotion& motion,VolumeStepObserver* observer=nullptr);
    double ThroughM3(MacAxis axis,int i,int j,int k) const override;
    void compactFlight(double ratio);
    void momentum();
    void diffuse(double dt);
    void wallDrag(double dt);
    void edgeLoss(double dt);
public:
    VolumeTransport(MacGrid& target,bool wrap);
    StepResult Prepare(const std::vector<VolumeGate>& gates);
    StepResult Step(double dt,VolumeStepObserver* observer=nullptr);
    double Deposit(std::size_t i) const { return slots[i].deposit; }
    std::size_t WallGapSeal(std::size_t i) const;
    double WetFace(std::size_t i,int axis,bool positive,double u,double v,double& column) const;
    StepResult Prescribed(double start,const std::vector<double>& ends,const VolumeMotion& motion);
};

}
