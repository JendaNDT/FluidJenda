#include "FluidJenda/Volume3D.h"
#include <algorithm>
#include <limits>
#include <new>

namespace FluidJenda {
namespace {
bool product(std::size_t a,std::size_t b,std::size_t& out)
{
    if (b && a>std::numeric_limits<std::size_t>::max()/b) return false;
    out=a*b;
    return true;
}

bool countField(std::size_t x,std::size_t y,std::size_t z,std::size_t stride,
                std::size_t& count,std::size_t& total)
{
    std::size_t bytes;
    if (!product(x,y,count) || !product(count,z,count) || !product(count,stride,bytes) ||
        bytes>std::size_t(std::numeric_limits<std::ptrdiff_t>::max()) ||
        bytes>std::numeric_limits<std::size_t>::max()-total) return false;
    total+=bytes;
    return true;
}

bool resolved(double lo,double hi,double dx)
{
    return std::isfinite(lo) && std::isfinite(hi) && lo<hi &&
           lo+dx*.5>lo && hi-dx*.5<hi;
}

std::size_t offset(int i,int j,int k,int nx,int ny)
{
    return (std::size_t(k)*ny+j)*nx+i;
}

bool fraction(double value) { return value>=0 && value<=1; }

// Decimal fill depths can differ from k*dx by one rounding unit. Resolve
// the initial box in layer coordinates only; never change supplied masks.
double fillLayers(const VolumeConfig& c)
{
    const double layers=c.depthM/c.dx;
    const double nearest=std::round(layers);
    if (std::abs(layers-nearest)<=2*std::numeric_limits<double>::epsilon()*layers)
        return nearest;
    return layers;
}
}

StepResult MacGrid::Estimate(const VolumeConfig& c,VolumeBudget& out)
{
    const int largest=std::numeric_limits<int>::max();
    if (!c.id || c.nx<=0 || c.ny<=0 || c.nz<=0 ||
        c.nx==largest || c.ny==largest || c.nz==largest ||
        !(c.dx>0 && std::isfinite(c.dx)) || !(c.gravity>=0 && std::isfinite(c.gravity)) ||
        !(c.depthM>=0 && fillLayers(c)<=c.nz) ||
        !(c.minDt>0 && c.maxDt>=c.minDt && std::isfinite(c.maxDt)) ||
        !(c.cfl>0 && c.cfl<=.4) || c.maxIterations<0 ||
        !(c.boundaryDrag>=0 && c.boundaryDrag<=1.) ||
        !(c.obstacleDrag>=0 && c.obstacleDrag<=1.) ||
        (c.experimentalCompact && !c.experimentalFlight) ||
        (c.experimentalIsolated && !c.experimentalCompact) ||
        (c.experimentalEdgeLoss && !c.experimentalCuts) ||
        (c.experimentalContact && !(c.experimentalImpact && c.experimentalDeposition)) ||
        (c.experimentalMomentum && !c.experimentalFlight) ||
        (c.experimentalCorners && !(c.experimentalCuts && c.experimentalMomentum)) ||
        !(c.experimentalRimHeightM>=0. && std::isfinite(c.experimentalRimHeightM)) ||
        (c.experimentalRimHeightM && !(c.experimentalCorners && c.experimentalContact)) ||
        (c.experimentalCapture && !(c.experimentalCompact && c.experimentalDeposition)) ||
        !(c.experimentalYScale>=1. && c.experimentalYScale<=2.) ||
        (c.experimentalYScale!=1. && !c.experimentalImpact) ||
        !(c.airBulkPa>=0 && std::isfinite(c.airBulkPa)) ||
        !(c.pressureTolerance>0 && c.pressureTolerance<=1.e-7) ||
        !(c.divergenceTolerance>0 && c.divergenceTolerance<=1.e-5))
        return {StepStatus::Invalid,"invalid box, fill or time limits",c.id};

    const Point3 hi=c.Upper();
    if (!resolved(c.origin.x,hi.x,c.dx) || !resolved(c.origin.y,hi.y,c.dx) ||
        !resolved(c.origin.z,hi.z,c.dx))
        return {StepStatus::Invalid,"unresolvable coordinates",c.id};

    const std::size_t x=c.nx,y=c.ny,z=c.nz;
    VolumeBudget b;
    if (!countField(x,y,z,sizeof(VolumeCell),b.cells,b.bytes) ||
        !countField(x+1,y,z,sizeof(VolumeFace),b.faces[0],b.bytes) ||
        !countField(x,y+1,z,sizeof(VolumeFace),b.faces[1],b.bytes) ||
        !countField(x,y,z+1,sizeof(VolumeFace),b.faces[2],b.bytes) ||
        !product(b.cells,WorkspacePerCell(),b.projectionBytes) ||
        !product(b.cells,TransportPerCell()+(c.experimentalCompact ? 1u : 0u),b.transportBytes))
        return {StepStatus::Invalid,"field size overflow",c.id};

    const double cube=c.dx*c.dx*c.dx;
    if (!(cube>0 && std::isfinite(c.material.MassKg(cube*double(b.cells)))) ||
        !std::isfinite(c.material.HydrostaticPressurePa(c.nz*c.dx,c.gravity)))
        return {StepStatus::Invalid,"unrepresentable physical scale",c.id};

    out=b; // available even when the caller must raise its limit
    if (b.bytes>c.maxBytes) return {StepStatus::OutOfBudget,"region field limit",c.id};
    return {};
}

const VolumeCell* MacGrid::Cell(int i,int j,int k) const
{
    if (i<0 || i>=config.nx || j<0 || j>=config.ny || k<0 || k>=config.nz) return nullptr;
    return &cells[offset(i,j,k,config.nx,config.ny)];
}

const VolumeFace* MacGrid::Face(MacAxis axis,int i,int j,int k) const
{
    const auto a=static_cast<std::size_t>(axis);
    const int nx=config.nx+(a==0), ny=config.ny+(a==1), nz=config.nz+(a==2);
    if (a>=3 || i<0 || i>=nx || j<0 || j>=ny || k<0 || k>=nz) return nullptr;
    return &faces[a][offset(i,j,k,nx,ny)];
}

bool MacGrid::Contains(Point3 p) const
{
    const Point3 lo=config.origin, hi=config.Upper();
    return p.x>=lo.x && p.x<hi.x && p.y>=lo.y && p.y<hi.y && p.z>=lo.z && p.z<hi.z;
}

StepResult MacGrid::Build(const VolumeRegion& region)
{
    config=region.config;
    const auto& c=config;
    if (auto result=Estimate(c,budget); !result) return result;
    cells.reset(new(std::nothrow) VolumeCell[budget.cells]);
    if (!cells) return {StepStatus::OutOfBudget,"cell allocation",c.id};

    const double area=c.dx*c.dx;
    const double layers=fillLayers(c);
    double sum=0, compensation=0;
    bool anyOpen=false;
    std::size_t n=0;
    for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) for (int i=0;i<c.nx;++i,++n) {
        VolumeCell value;
        value.alpha=layers>=k+1 ? 1. : std::max(0.,layers-k);
        if (region.seed) value=region.seed->Cell(i,j,k,value);
        if (!fraction(value.alpha) || !fraction(value.beta) || !std::isfinite(value.pressurePa) ||
            !std::isfinite(value.gasPa) || (value.gasPa && (!value.beta || value.alpha==1)) ||
            (!value.beta && value.alpha))
            return {StepStatus::Invalid,"cell fractions or pressure",c.id,n};
        cells[n]=value;
        anyOpen|=value.beta>0;
        const double add=value.alpha*value.beta-compensation;
        const double next=sum+add;
        compensation=(next-sum)-add;
        sum=next;
    }
    if (!anyOpen) return {StepStatus::Invalid,"no open cells",c.id};
    volume=sum*(area*c.dx);
    if (!std::isfinite(c.material.MassKg(volume)))
        return {StepStatus::Invalid,"mass overflow",c.id};

    double speedBound=0;
    for (int a=0;a<3;++a) {
        faces[a].reset(new(std::nothrow) VolumeFace[budget.faces[a]]);
        if (!faces[a]) return {StepStatus::OutOfBudget,"face allocation",c.id};
        const int x=(a==0), y=(a==1), z=(a==2);
        double speed=0;
        n=0;
        for (int k=0;k<c.nz+z;++k) for (int j=0;j<c.ny+y;++j) for (int i=0;i<c.nx+x;++i,++n) {
            const auto* left=Cell(i-x,j-y,k-z);
            const auto* right=Cell(i,j,k);
            const bool open=left && right && left->beta>0 && right->beta>0;
            VolumeFace value{0,open ? area : 0,0};
            if (region.seed) value=region.seed->Face(static_cast<MacAxis>(a),i,j,k,value);
            if (!(value.areaM2>=0 && value.areaM2<=area) || (!open && value.areaM2) ||
                !std::isfinite(value.speed) || !std::isfinite(value.wallSpeed) ||
                (!value.areaM2 && value.speed!=value.wallSpeed))
                return {StepStatus::Invalid,"face area or normal speed",c.id,n};
            faces[a][n]=value;
            speed=std::max({speed,std::abs(value.speed),std::abs(value.wallSpeed)});
        }
        speedBound+=speed; // conservative sum of axis maxima, including walls
    }
    UpdateStepLimit(speedBound);
    if (!(dt>0)) return {StepStatus::Invalid,"time limit underflow",c.id};
    return {};
}

void MacGrid::UpdateStepLimit(double speedBound)
{
    const auto& c=config;
    const double area=c.dx*c.dx;
    dt=c.maxDt;
    if (speedBound>0) dt=std::min(dt,c.cfl*c.dx/speedBound);
    if (c.gravity>0) dt=std::min(dt,std::sqrt(c.cfl*c.dx/c.gravity));
    const double nu=c.material.KinematicViscosityM2s();
    if (nu>0) dt=std::min(dt,area/(6*nu));
}
}
