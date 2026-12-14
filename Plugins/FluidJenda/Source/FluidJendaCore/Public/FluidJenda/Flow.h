#pragma once
#include <cstddef>
#include <vector>

namespace FluidJenda
{
struct State {
    double h = 0, qx = 0, qy = 0; // m, m²/s, m²/s
};
struct Cell {
    State water;
    double bed = 0;
    // Crest elevations on the positive x/y faces. Lower than any modelled bed by default.
    double east = -1.e100, north = -1.e100;
    bool solid = false;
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
    Flow(int columns, int rows, double cellSize);
    const int nx, ny;
    const double dx;
    std::vector<Cell> cells;
    std::vector<Forcing> sources;
    double time = 0, added = 0, lost = 0;
    double roughness = 0, dry = 1.e-10;
    bool openEast = false;
    double downstreamLevel = -1.e100; // stage at rest, below bed by default (free outlet)
    int section = -1; // x index of first column to the right of a gauged cross section
    double crossed = 0;
    std::size_t steps = 0, evaluations = 0, retries = 0, badCell = 0;
    double Volume() const;
    // Atomic change. Solid footprints displace water only to accessible adjacent cells.
    bool EditTerrain(const std::vector<BedEdit>& edits, double maxReceiverDepth);
    // One CFL-limited step towards the absolute end time. The current state survives failure.
    // A subdomain can retain the CFL constraint of an omitted, quiescent pool.
    // The bound (m/s per axis) can only shorten the step.
    bool Step(double end, double minSignalSpeed = 0);
    bool Advance(double end);
    // Laboratory method B, only for the flat 1D channel without structures or sources.
    bool StepMuscl(double end);
private:
    std::vector<State> next;
};
}
