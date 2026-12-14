#pragma once
#include "FluidJenda/Flow.h"
#include <cstdint>
#include <memory>

namespace Lab
{
// Shared geometry downstream of the dam. Positions are in world metres.
double RiverBed(double x, double y);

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
};

class Valley {
public:
    // Resolution is cells per metre, including in version 1 save files.
    static constexpr int MaxResolution=4;
    static constexpr int Width=128, Height=64;
    static constexpr int MaxCells=Width*Height*MaxResolution*MaxResolution;
    static constexpr int MaxBytes=24*MaxCells+256;
    static constexpr bool Supports(int r) { return r==1 || r==2 || r==4; }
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
    bool Tick(); // one tenth of a simulated second, independent of rendering
    std::vector<std::uint8_t> Encode() const;
    static std::unique_ptr<Valley> Decode(const std::vector<std::uint8_t>& bytes);
private:
    void UpdateBreach();
    double Depth(double x, double y) const;
    void Measure();
    void CheckWheels();
    void MoveWater(double dt);
};
}
