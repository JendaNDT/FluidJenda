#pragma once
#include "FluidJenda/FluidMaterial.h"
#include "FluidJenda/Point3.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <vector>

namespace FluidJenda {

enum class StepStatus { Ready, RetrySmallerDt, Conflict, Invalid, Unsupported, OutOfBudget };
struct StepResult {
    StepStatus status=StepStatus::Ready;
    const char* reason="";
    std::uint64_t region=0;
    std::size_t index=std::size_t(-1);
    double recommendedDt=0, residual=0;
    explicit operator bool() const { return status==StepStatus::Ready; }
};

struct VolumeConfig {
    std::uint64_t id=0; // zero reserved for "no owner"
    Point3 origin;      // lower corner, m
    int nx=0, ny=0, nz=0;
    double dx=0, depthM=0; // initial fill measured up from origin.z
    FluidMaterial material=FluidMaterial::Water();
    double gravity=9.81; // magnitude along -Z, m/s^2
    double minDt=1e-9, maxDt=1./60., cfl=.4;
    std::size_t maxBytes=256u<<20; // field payload of this grid
    int maxIterations=1600;
    double pressureTolerance=1.e-9, divergenceTolerance=1.e-6;
    // Linearised adiabatic air at one atmosphere. Zero vents every cavity.
    double airBulkPa=1.4*101325.;
    // Pokus v68 pro volnou hladinu. Mění přenos hybnosti a projekci
    // u odvětraného rozhraní. Čas a síla nárazu zatím závisejí na síti.
    bool experimentalImpact=false;
    // Pokus v68 pro rozptýlenou vodu a přenos zatížení nad mezerou.
    bool experimentalSpray=false;
    // Laboratorní transformace pro volnou hladinu bez zdrojů. Síť,
    // rychlosti stěn a objemy zůstávají ve výpočetních souřadnicích.
    // Fyzické y, vy a objem násobí volající měřítkem s. Tlak v Pa
    // se nemění. Pro běžnou krychlovou síť je s = 1.
    double experimentalYScale=1.;
    // Pokusná volná hladina se zadanými průřezy a dopadem kapek.
    bool experimentalCuts=false, experimentalDeposition=false;
    // Bezrozměrný kvadratický odpor tečného pohybu u pevných stěn.
    // Nula zachovává volný skluz. Spodní hranice Y může být rovinou souměrnosti.
    double boundaryDrag=0, obstacleDrag=0;
    bool symmetryLowY=false;
    // Přenos nerozlišeného výstřiku bez předpokladu jediné rovinné hladiny.
    bool experimentalFlight=false;
    // Omezit numerický rozptyl sousedních toků oddělené vody.
    bool experimentalCompact=false;
    // Omezit korekci rozptylu na kapky bez souseda v tlakové projekci.
    bool experimentalIsolated=false;
    // Při dopadu řídké vody oddělit svislou rychlost letu od filmu na dně.
    bool experimentalCapture=false;
    // Pokusná místní ztráta při rozšíření stoupajícího proudu nad hranou.
    bool experimentalEdgeLoss=false;
    // Odvětraná mezera pod souvislým listem vody a reakce při dosednutí.
    bool experimentalContact=false;
    // Tlakový impuls působí na stejnou hmotnost jako přenos hybnosti.
    bool experimentalMomentum=false;
    // Pokusné rozdělení hmotnosti mezi nestejně otevřené stěny u hran.
    bool experimentalCorners=false;
    // Výška pevné překážky pro pokusnou korekci při nedostatečném
    // rozlišení. Nula zachovává původní přenos. Dělení sítě se nemění.
    double experimentalRimHeightM=0.;
    bool CoarseRim() const { return experimentalRimHeightM>0. && experimentalRimHeightM<5.*dx; }
    Point3 Upper() const { return origin+Point3{nx*dx,ny*dx,nz*dx}; }
};

enum class MacAxis { X, Y, Z };
struct VolumeBudget {
    std::size_t cells=0;
    std::array<std::size_t,3> faces{};
    std::size_t bytes=0;
    std::size_t projectionBytes=0; // temporary workspace for one grid
    std::size_t transportBytes=0;
};

struct VolumeCell {
    double alpha=0, beta=1; // liquid/open volume, open/total volume
    double pressurePa=0;    // gauge at cell centre
    double gasPa=0;         // gauge in a cavity or sealed wall gap, also in mixed cells
    bool sealsAir=false;    // previous liquid boundary of a resolved pocket
    bool flooded=false;     // suppress wall-gap nucleation in formerly full water
    // A continuous sheet traps air. An existing seal opens when the
    // interface passes the centre, even across a change of gas model.
    bool GasPath() const { return alpha<(sealsAir ? .5 : 1.-1.e-12); }
};
struct VolumeFace {
    double speed=0, areaM2=0, wallSpeed=0; // normal speeds along +axis in m/s
};

// Optional initial data, evaluated once per element in fixed X-fast order.
// Values are passed by copy. No writable handle to a published field escapes.
struct VolumeSeed {
    virtual ~VolumeSeed()=default;
    virtual VolumeCell Cell(int,int,int,VolumeCell box) const { return box; }
    virtual VolumeFace Face(MacAxis,int,int,int,VolumeFace box) const { return box; }
};
// Jediný nepohyblivý kvádr rovnoběžný s osami. Meze jsou v počtech
// buněk od počátku sítě. Převod z metrů může být na každé ose jiný.
struct VolumeObstacle {
    Point3 low, high;
    double Solid(int i,int j,int k,int face=-1) const {
        const double a[]={low.x,low.y,low.z}, b[]={high.x,high.y,high.z};
        const int index[]={i,j,k};
        double product=1.;
        for (int d=0;d<3;++d) {
            const double x=index[d];
            if (face==d) {
                if (x<a[d] || x>b[d]) return 0.;
            } else {
                const double left=a[d]>x ? a[d] : x;
                const double right=b[d]<x+1 ? b[d] : x+1;
                if (right<=left) return 0.;
                product*=right-left;
            }
        }
        return product;
    }
};

struct VolumeRegion {
    VolumeConfig config;
    const VolumeSeed* seed=nullptr; // borrowed only for Prepare
};

struct VolumeProbe {
    int i=0, j=0, k=0;
    Point3 centre, velocity; // m, m/s
    VolumeCell cell;
    std::uint64_t region=0, revision=0;
    double time=0;
};

// Fixed-volume recirculation. Positive flow injects at the specified velocity,
// negative flow removes water at the current cell-centred velocity.
struct VolumeSource {
    std::uint64_t region=0;
    int i=0, j=0, k=0;
    double flowM3s=0;
    Point3 velocity;
};

struct TransportStats {
    std::size_t sweeps=0, limited=0;
    std::size_t remaps=0;
    double depositedNs=0; // svislá hybnost předaná dnu ve výpočetní oblasti
    double maxVolumeErrorM3=0, roundoffM3=0, maxCourant=0;
    double minAlpha=1, maxAlpha=0;
};

// Square footprint one cell wide, clipped to a stationary wall. Anchor
// on the adjacent fluid cell. u,v in [-.5,.5] are centre offsets in cell
// units in cyclic order (X -> Y,Z). intoFluid is the sign of the normal.
struct WallProbe {
    std::uint64_t region=0;
    MacAxis normal=MacAxis::X;
    int i=0,j=0,k=0;
    double u=0,v=0;
    int intoFluid=1;
};
struct WallReading {
    // Area-averaged gauge pressure at the last projection, integral over
    // all accepted substeps in the interval, positive peak and its time.
    double pressurePa=0, impulsePaS=0, peakPa=0, peakTime=0;
    // Wetted fraction at the last projection, and a diagnostic
    // integral with the same interpolation but without wet-area weighting.
    double wetFraction=0, unweightedImpulsePaS=0;
    double gasImpulsePaS=0, filmImpulsePaS=0;
    double dropImpulsePaS=0; // samostatná část celkového impulsu
};
struct ProjectionStats {
    static constexpr std::size_t MaxProbes=16;
    std::array<WallReading,MaxProbes> walls{}; // indexed as in VolumeInputs
    std::size_t steps=0, iterations=0, components=0, closed=0;
    double minDt=0, maxDt=0;
    double residual=0, maxDivergenceDt=0, peakSpeed=0, peakTime=0;
    std::size_t maxPockets=0; // resolved gas regions plus local sealed wall columns
    double maxAbsGasPa=0;
    // Extremes of linear extrapolation from the first two wet layers at the floor.
    bool hasFloor=false;
    double minFloorPa=0, maxFloorPa=0, minFloorTime=0, maxFloorTime=0;
    double injectedKg=0, removedKg=0, sourceEnergyJ=0;
    Point3 sourceImpulseNs;
};

class FLUIDJENDACORE_API MacGrid {
public:
    static StepResult Estimate(const VolumeConfig& config, VolumeBudget& out);
    const VolumeConfig& Config() const { return config; }
    const VolumeBudget& Budget() const { return budget; }
    double VolumeM3() const { return volume; }
    double MassKg() const { return config.material.MassKg(volume); }
    double StepLimit() const { return dt; }
    const ProjectionStats& Projection() const { return stats; } // last dynamics interval
    const TransportStats& Transport() const { return transport; }
    const VolumeCell* Cell(int i,int j,int k) const;
    const VolumeFace* Face(MacAxis axis,int i,int j,int k) const;
    bool Contains(Point3 position) const; // half-open box
private:
    friend class DomainWorld;
    friend class PressureProjection;
    friend class VolumeTransport;
    MacGrid()=default;
    // Na vodorovném řezu rozhoduje výška filmu nad dnem. Zaplněná
    // buňka se vždy účastní projekce i při velmi malé volné výšce.
    bool Sparse(std::size_t i) const {
        const auto& cell=cells[i];
        return cell.alpha<.1 || (config.experimentalCapture && cell.alpha<1.-1.e-12 &&
            cell.alpha*cell.beta<.1 && !faces[2][i].areaM2 &&
            faces[2][i+std::size_t(config.nx)*config.ny].areaM2>=config.dx*config.dx*(1.-1.e-12));
    }
    StepResult Build(const VolumeRegion& region);
    static std::size_t WorkspacePerCell();
    static std::size_t TransportPerCell();
    void UpdateStepLimit(double speedBound);
    ProjectionStats stats;
    TransportStats transport;
    VolumeConfig config;
    VolumeBudget budget;
    std::unique_ptr<VolumeCell[]> cells;
    // Undeformed voxel parcels for a continuous rigid motion. A trial
    // owns its data, so a change of motion cannot affect older snapshots.
    std::unique_ptr<double[]> parcels;
    double shift[3]{},pivot[3]{},angle=0;
    int rotation=-1;
    std::array<std::unique_ptr<VolumeFace[]>,3> faces;
    double volume=0, dt=0;
};

struct VolumeMarker {
    double time=0;
    std::uint64_t id=0, region=0;
};
struct FLUIDJENDACORE_API VolumeState {
    std::uint64_t revision=0;
    double time=0;
    std::vector<std::shared_ptr<const MacGrid>> grids; // ascending region ID
    std::vector<VolumeMarker> events; // only the last committed interval
    const MacGrid* Find(std::uint64_t id) const;
    // Cell-centred reading. Partial cells report fractions, not a point phase.
    bool Probe(Point3 position,VolumeProbe& out) const;
};
using VolumeSnapshot=std::shared_ptr<const VolumeState>;

enum class VolumeMode { Dynamics, Timeline, FreeSurface, Advection };

// Prescribed divergence-free motion for periodic transport experiments.
struct VolumeMotion {
    Point3 velocity, angularVelocity, centre; // m/s, rad/s, world metres
};

// A vertical gate on an internal X face. Apply at the interval start.
// The open part spans the entire width from the floor up to openLayers.
struct VolumeGate {
    std::uint64_t region=0;
    int plane=0, openLayers=0;
};

// Přijatý objem vody za podkrok po omezení dárců i příjemců.
// Dolní stěna buňky v dané ose, kladně ve směru osy, v m³ včetně
// příčného měřítka. Za hranicemi vrací nulu. Jen po dobu odečtu.
struct VolumeTransfers {
    virtual double ThroughM3(MacAxis axis,int i,int j,int k) const=0;
protected:
    ~VolumeTransfers()=default;
};

// Odečet uvnitř pokusu o krok s volnou hladinou. Odkaz na mřížku je
// platný jen po dobu volání. Odečty lze zveřejnit až po úspěšném Commit,
// při zamítnutí pokusu musí volající celý jeho záznam zahodit.
struct VolumeStepObserver {
    virtual ~VolumeStepObserver()=default;
    // Jen pro tokový přenos, před změnou zaplnění a rychlostí. Přímý
    // posun celého útvaru nemá stěnové toky, proto jej zde nehlásíme.
    virtual void ObserveTransfer(const MacGrid&,const VolumeTransfers&) {}
    virtual void Observe(const MacGrid& grid,double start,double end)=0;
};

struct VolumeInputs {
    std::uint64_t revision=0;
    VolumeMode mode=VolumeMode::Dynamics;
    std::vector<VolumeMarker> markers; // in (time,endTime]
    std::vector<VolumeSource> sources{}; // constant during the entire interval
    VolumeMotion motion{};
    std::vector<VolumeGate> gates{};
    std::vector<WallProbe> walls{};
    double maxSubstep=0; // optional cap for atomic retries, zero uses grid limits
    bool settleTraces=false; // damp unresolved residual films, never remove volume
    VolumeStepObserver* observer=nullptr;
};

class VolumeTrial {
public:
    VolumeTrial()=default;
    VolumeTrial(const VolumeTrial&)=delete;
    VolumeTrial& operator=(const VolumeTrial&)=delete;
    const std::vector<double>& Ends() const { return ends; }
    void Discard() { base.reset(); next.reset(); ends.clear(); }
private:
    friend class DomainWorld;
    VolumeSnapshot base,next;
    std::vector<double> ends; // absolute substep boundaries
};

// One coordinating thread per world. Pass acquired snapshots to readers.
class FLUIDJENDACORE_API DomainWorld {
public:
    explicit DomainWorld(std::size_t fieldBytes=512u<<20);
    DomainWorld(const DomainWorld&)=delete;
    DomainWorld& operator=(const DomainWorld&)=delete;
    StepResult Prepare(const std::vector<VolumeRegion>& regions, double initialTime=0);
    StepResult Prepare(const VolumeConfig& config) { return Prepare(std::vector<VolumeRegion>{{config}}); }
    StepResult Reset();
    VolumeSnapshot AcquireSnapshot() const { return current; }
    std::size_t LiveBytes() const { return used->load(); }
    StepResult TryAdvance(double endTime,const VolumeInputs& inputs,VolumeTrial& trial) const;
    StepResult Commit(VolumeTrial& trial);
private:
    std::size_t limit;
    std::shared_ptr<std::atomic<std::size_t>> used;
    VolumeSnapshot current;
    std::uint64_t revision=0;
    bool preparing=false;
    StepResult Project(const std::vector<double>& ends,const VolumeInputs& inputs,
                       VolumeState& next) const;
};

}
