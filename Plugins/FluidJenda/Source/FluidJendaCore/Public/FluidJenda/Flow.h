#pragma once
#include "FluidJenda/FluidMaterial.h"
#include <cmath>
#include <cstddef>
#include <vector>

namespace FluidJenda
{
struct State {
    double h = 0, qx = 0, qy = 0; // m, m²/s, m²/s
    // The dry threshold regularizes velocity only. A positive film still owns water.
    bool Valid() const {
        return h>=0 && std::isfinite(h) && std::isfinite(qx) && std::isfinite(qy) &&
               (h>0 || (qx==0 && qy==0));
    }
};
struct Cell {
    State water;
    double bed = 0;
    // Crest elevations on the positive x/y faces. Lower than any modelled bed by default.
    double east = -1.e100, north = -1.e100;
    bool solid = false;
    bool Valid() const {
        return water.Valid() && (!solid || water.h==0) &&
               std::isfinite(bed) && std::isfinite(east) && std::isfinite(north);
    }
};
// Incoming flux per metre of a vertical face. Positive x points east.
// Normal momentum includes the pressure and receiving-side bed correction.
// An inactive face is a local reflecting wall, not a zero-pressure opening.
struct FaceFlux {
    double volume = 0, normal = 0, tangent = 0; // m²/s, m³/s², m³/s²
    bool active = false;
};
// Transfers across a joined edge over ONE accepted step. Volume by
// direction (m³), impulses positive east/north per unit density (m⁴/s).
// The two normal impulses include the respective bed corrections.
struct InterfaceTransfer {
    double forward=0, reverse=0;
    double westNormal=0, eastNormal=0, tangent=0;
    double Net() const { return forward-reverse; }
};
struct BedEdit {
    std::size_t cell;
    double elevation;
    bool solid = false;
};
struct Forcing {
    // Piecewise linear hydrograph active on [begin, end). Negative cell = uniform rain (m/s).
    double begin, end, first, last;
    int cell = -1; // local sources use m³/s
};
// Optional diagnostic for a single-grid solver attempt. Never used to
// publish trial transfers to the simulation or to a neighbouring grid.
struct RejectedStep {
    double start=0, dt=0, incoming=0, outgoing=0, section=0;
    std::size_t failedCell=0;
    std::vector<Cell> before;
    std::vector<State> proposed;
    std::vector<Forcing> sources;
};
struct Transfer {
    std::size_t source, destination;
    double requested, accepted = 0;
};
// Simultaneous equal priority transfers, constrained first by supply, then by capacity.
FLUIDJENDACORE_API bool Allocate(std::vector<Transfer>& jobs, const std::vector<double>& stock,
                               const std::vector<double>& room);

class FLUIDJENDACORE_API Flow
{
public:
    class StepGuard;
    Flow(int columns, int rows, double cellSize, FluidMaterial fluid={});
    const int nx, ny;
    const double dx;
    std::vector<Cell> cells;
    std::vector<Forcing> sources;
    // Optional on the 2D Step path. Resize to ny to prescribe the west edge
    // or to sample the receiving side of section on each accepted step.
    std::vector<FaceFlux> westFlux, sectionFlux;
    // Alternative west boundary for Step: one exterior cell per row.
    // Held fixed until the caller updates it; never part of Volume().
    // Cannot be combined with prescribed westFlux. The accepted exchange
    // uses the same convention as sectionFlux and excludes wall reactions.
    std::vector<Cell> westGhost;
    const std::vector<FaceFlux>& WestExchange() const { return exchange; }
    double lastDt = 0;
    double time = 0, added = 0, lost = 0;
    double roughness = 0, dry = 1.e-10;
    bool openEast = false;
    double downstreamLevel = -1.e100; // stage at rest, below bed by default (free outlet)
    int section = -1; // x index of first column to the right of a gauged cross section
    double crossed = 0;
    std::size_t steps = 0, evaluations = 0, retries = 0, badCell = 0;
    FluidMaterial Material() const { return material; }
    double Volume() const;
    double MassKg() const { return material.MassKg(Volume()); }
    // Signed eastward rates (m³/s) across internal x faces at stride,
    // 2*stride, ... before Step. Integrate with the accepted lastDt.
    bool Discharges(int stride, std::vector<double>& rates) const;
    // Atomic change. Solid footprints displace water along open paths below the original surface.
    bool EditTerrain(const std::vector<BedEdit>& edits, double maxReceiverDepth);
    // One CFL-limited step towards the absolute end time. The current state survives failure.
    // A subdomain can retain the CFL constraint of an omitted, quiescent pool.
    // The bound (m/s per axis) can only shorten the step.
    bool Step(double end, double minSignalSpeed = 0);
    // Capture the first rejected trial even if a shorter retry succeeds.
    // Reverse visitation is a numerical consistency check, not a second solver.
    bool DiagnosticStep(double end, RejectedStep& rejected, bool reverse=false);
    // Join this grid's east edge to the entire west edge of east.
    // Equal resolution or two fine eastern rows per western row.
    // Internal transfers are excluded from both grids' added/lost.
    // On failure neither grid commits and transfer is unchanged.
    bool StepCoupled(Flow& east, double end, InterfaceTransfer& transfer);
    bool Advance(double end);
    // Laboratory method B, only for the flat 1D channel without structures or sources.
    bool StepMuscl(double end);
private:
    friend class RegionCodec;
    const FluidMaterial material;
    struct Budget { double incoming=0, exit=0, flow=0; };
    enum class Trial { Ready, Retry, Invalid };
    bool Limits(double& end, double& ax, double& ay, bool flowX);
    bool StepImpl(double end,double minSignalSpeed,RejectedStep* rejected,bool reverse);
    Trial Evaluate(double dt, Budget& budget, bool joinedWest, bool joinedEast,bool reverse=false);
    void Commit(double end, double dt, const Budget& budget, bool publish);
    std::vector<State> next, eastDelta;
    std::vector<FaceFlux> trialExchange, exchange;
    std::vector<Cell> undoCells; // StepGuard scratch, allocated only on first transaction
};

// Group multiple Step calls into one transaction. Covers cell edits, published
// fluxes and solver counters. Configuration and sources stay fixed throughout.
class FLUIDJENDACORE_API Flow::StepGuard {
public:
    explicit StepGuard(Flow& grid);
    StepGuard(const StepGuard&)=delete;
    StepGuard& operator=(const StepGuard&)=delete;
    ~StepGuard();
    void Commit() { committed=true; }
private:
    Flow& grid;
    std::vector<Cell> cells;
    std::vector<FaceFlux> sectionFlux,exchange;
    double lastDt,time,added,lost,crossed;
    std::size_t steps,evaluations,retries,badCell;
    bool committed=false;
};
}
