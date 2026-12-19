#pragma once
#include "FluidJenda/Flow.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>

namespace Lab
{
// Shared geometry downstream of the dam. Positions are in world metres.
double RiverBed(double x, double y);

// Shared by the complete valley and the upstream block in the coupled test.
void ApplyBreach(FluidJenda::Flow& field,double elapsed);

struct Closure {
    bool closed = false;
    double clearFrom = -1;
    void Update(double depth, double limit, double time);
};

struct Drive {
    enum Phase { Idle, Moving, Arrived, Stopped };
    Phase phase = Idle;
    int route = 0, profile = 0;
    double y = 8, peak = 0, peakTime = 0;
    int wheel = 0;
    using Depths=std::array<double,4>; // front left/right, rear left/right
    static constexpr double Start=8, Finish=56, Speed=4;
    double WheelX(int k) const { return (route?102.:65.)+(k%2==0?.8:-.8); }
    double WheelY(int k) const { return y+(k<2?1.2:-1.2); }
    double Limit() const { return profile?.30:.20; }
    void Observe(const Depths& h, double time);
    // Shared by the live scene and parallel departures in the test harness.
    template<class Read> bool Advance(double startY,double start,double end,double now,
                                      double dx,Read read) {
        if (phase!=Moving || (dx>=.4 && now!=end)) return true;
        const double goal=std::min(Finish,startY+(now==end?.4:Speed*(now-start)));
        while (phase==Moving && y<goal) {
            y=std::min(goal,y+dx);
            if (y>Finish-1.e-9) y=Finish;
            if (!read()) return false;
        }
        return true;
    }
};

class Valley {
public:
    // Resolution is cells per metre, including in version 1 save files.
    static constexpr int MaxResolution=8;
    static constexpr int Width=128, Height=64;
    static constexpr int MaxCells=Width*Height*MaxResolution*MaxResolution;
    static constexpr int MaxBytes=24*MaxCells+256;
    static constexpr bool Supports(int r) { return r==1 || r==2 || r==4 || r==8; }
    explicit Valley(int resolution = 1);
    FluidJenda::Flow field;
    double initial = 0, gate = 0, target = 0, breachStart = -1, discharge = 0;
    int tick = 0, closeAt = 0, roadCm = 0;
    bool culvert = false;
    double pipeFlow = 0, pipeVolume = 0;
    double gaugeA = 0, ford = 0, bypass = 0;
    Closure routes[2][2]; // profile, route
    Drive drive;
    void Open(double fraction);
    void Ramp(double fraction);
    void Pulse();
    void Breach();
    bool SetRoad(int heightCm, bool withCulvert);
    bool StartDrive(int route, int profile);
    // A passive test vehicle samples the same four cells as the live drive.
    bool CheckWheels(Drive& car) const;
    // One tenth of a second. Observers read tentative substeps and must stage
    // external outputs until success. Returning false rejects the whole tick.
    using Observer=std::function<bool(const FluidJenda::Flow&)>;
    bool Tick(const Observer& observe={});
    enum class Observation { Continue, StopSampling, Reject };
    enum class TickResult { Accepted, ObserverRejected, FlowFailed, DriveFailed };
    using StepObserver=std::function<Observation(const FluidJenda::Flow&)>;
    TickResult TickObserved(const StepObserver& observe);
    std::vector<std::uint8_t> Encode() const;
    static std::unique_ptr<Valley> Decode(const std::vector<std::uint8_t>& bytes,
                                          int maxResolution=MaxResolution);
private:
    void UpdateBreach();
    double Depth(double x, double y) const;
    void Measure();
    void MoveWater(double dt,double opening,double& pipeTotal);
};
}
