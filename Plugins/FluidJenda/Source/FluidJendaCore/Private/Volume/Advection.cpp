#include "Advection.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace FluidJenda {
namespace {
// Volume below a plane in a rectangular box. Reflect negative components
// first, then integrate the truncated simplex by inclusion-exclusion.
double fraction(double cut,double x,double y,double z)
{
    if (x<y) std::swap(x,y);
    if (x<z) std::swap(x,z);
    if (y<z) std::swap(y,z);
    const double extent=x+y+z;
    if (cut<=0) return 0;
    if (cut>=extent) return 1;
    const bool invert=cut>.5*extent;
    const double t=invert ? extent-cut : cut;
    double f;
    if (!y) f=t/x;
    else if (t>=y+z) f=(t-.5*(y+z))/x;
    else if (!z) f=.5*(t/x)*(t/y);
    else if (t<=z) f=(t/x)*(t/y)*(t/z)/6.;
    else {
        // Pro z < t < y+z jsou kladné přesahy za x a y nejvýše z.
        // Rozdíl krychlí vyčíslíme bez odečítání téměř stejných čísel.
        const auto corner=[z](double u) { return u>0 ? (u/z)*u*u : 0.; };
        f=(3*t*(t-z)+z*z-corner(t-x)-corner(t-y))/(6*x*y);
    }
    return invert ? 1-f : f;
}

struct Plane {
    double normal[3]{},cut=0;
    bool flat=false;
    void fit(double alpha)
    {
        const double scale=std::max({std::abs(normal[0]),std::abs(normal[1]),std::abs(normal[2])});
        if (!scale) { flat=true; return; }
        double w[3];
        for (int a=0;a<3;++a) {
            normal[a]/=scale;
            if (std::abs(normal[a])<1e-6) normal[a]=0;
            w[a]=std::abs(normal[a]);
        }
        double low=0, high=w[0]+w[1]+w[2];
        if (high==1) { cut=alpha; return; }
        for (int pass=0;pass<42;++pass) {
            const double mid=.5*(low+high);
            if (fraction(mid,w[0],w[1],w[2])<alpha) low=mid;
            else high=mid;
        }
        cut=.5*(low+high);
    }

    double slab(double alpha,int axis,bool positive,double width) const
    {
        if (flat) return alpha*width;
        double w[]={std::abs(normal[0]),std::abs(normal[1]),std::abs(normal[2])};
        const double shift=(positive==(normal[axis]>0)) ? (1-width)*w[axis] : 0;
        w[axis]*=width;
        return width*fraction(cut-shift,w[0],w[1],w[2]);
    }
};

Point3 prescribed(const VolumeMotion& motion,Point3 position)
{
    const auto r=position-motion.centre, w=motion.angularVelocity;
    return motion.velocity+Point3{w.y*r.z-w.z*r.y,w.z*r.x-w.x*r.z,w.x*r.y-w.y*r.x};
}
}

std::size_t MacGrid::TransportPerCell() { return sizeof(VolumeTransport::Slot)+sizeof(double); }

VolumeTransport::VolumeTransport(MacGrid& target,bool wrap)
    : grid(target),c(grid.config),n(grid.budget.cells),periodic(wrap),initial(grid.volume) {}

StepResult VolumeTransport::Prepare(const std::vector<VolumeGate>& gates)
{
    if (periodic && (c.experimentalCuts || c.experimentalDeposition))
        return {StepStatus::Unsupported,"Průřezy a kapky vyžadují volnou hladinu",c.id};
    if (c.experimentalCuts || c.experimentalDeposition || c.boundaryDrag || c.obstacleDrag || c.experimentalFlight) unobstructed=false;
    for (std::size_t g=0;g<gates.size();++g) {
        const auto& gate=gates[g];
        if (gate.region!=c.id) continue;
        if (gate.plane<=0 || gate.plane>=c.nx || gate.openLayers<0 || gate.openLayers>c.nz)
            return {StepStatus::Invalid,"invalid gate",c.id};
        for (std::size_t previous=0;previous<g;++previous)
            if (gates[previous].region==c.id && gates[previous].plane==gate.plane)
                return {StepStatus::Conflict,"duplicate gate command",c.id};
        for (int k=0;k<c.nz;++k) for (int j=0;j<c.ny;++j) {
            const auto idx=(std::size_t(k)*c.ny+j)*c.nx+gate.plane;
            auto& face=grid.faces[0][(std::size_t(k)*c.ny+j)*(c.nx+1)+gate.plane];
            const bool open=k<gate.openLayers && grid.cells[idx].beta && grid.cells[idx-1].beta;
            if (c.experimentalCuts && open && (grid.cells[idx].beta!=1 || grid.cells[idx-1].beta!=1))
                return {StepStatus::Unsupported,"Stavidlo protíná částečnou buňku",c.id,idx};
            face.areaM2=open ? c.dx*c.dx : 0;
            if (!open) face.speed=0;
        }
    }
    slots.reset(new(std::nothrow) Slot[n]{});
    if (!slots) return {StepStatus::OutOfBudget,"transport workspace",c.id};
    if (c.experimentalCompact) {
        revisit.reset(new(std::nothrow) unsigned char[n]);
        if (!revisit) return {StepStatus::OutOfBudget,"Kontrola omezených toků",c.id};
    }
    const int size[]={c.nx,c.ny,c.nz};
    const std::size_t stride[]={1,std::size_t(c.nx),std::size_t(c.nx)*c.ny};
    std::size_t i=0;
    for (int z=0;z<c.nz;++z) for (int y=0;y<c.ny;++y) for (int x=0;x<c.nx;++x,++i) {
        auto& s=slots[i];
        const int coord[]={x,y,z};
        const double beta=grid.cells[i].beta;
        if (!beta) unobstructed=false;
        if ((!c.experimentalCuts && beta!=0 && beta!=1) || (periodic && beta!=1))
            return {StepStatus::Unsupported,"transport requires whole solid cells",c.id,i};
        for (int a=0;a<3;++a) {
            const auto span=(size[a]-1)*stride[a];
            s.prev[a]=coord[a] ? i-stride[a] : (periodic ? i+span : n);
            s.next[a]=coord[a]+1<size[a] ? i+stride[a] : (periodic ? i-span : n);
            s.face[a]=&grid.faces[a][(std::size_t(z)*(c.ny+(a==1))+y)*(c.nx+(a==0))+x];
            const auto& face=*s.face[a];
            if (coord[a] && !face.areaM2) unobstructed=false;
            if (face.wallSpeed || (!c.experimentalCuts && face.areaM2 && face.areaM2!=c.dx*c.dx) ||
                (periodic && coord[a] && !face.areaM2))
                return {StepStatus::Unsupported,"transport requires stationary grid-aligned walls",c.id,i};
        }
    }
    return {};
}

// A gas layer between a solid face and a continuous sheet of water.
// Only a completely dry reconstructed face qualifies for local compression.
std::size_t VolumeTransport::WallGapSeal(std::size_t i) const
{
    // A fully wet cell can lose up to this much fill through the allowed
    // divergence residual. Do not turn that drift into a fresh air spring.
    if (grid.cells[i].flooded || 1-grid.cells[i].alpha<=c.divergenceTolerance) return n;
    const auto& s=slots[i];
    for (int a=0;a<3;++a) {
        const auto l=s.prev[a],r=s.next[a];
        const bool left=l<n && s.face[a]->areaM2;
        const bool right=r<n && slots[r].face[a]->areaM2;
        if (left==right) continue;
        const auto j=left ? l : r;
        if (grid.cells[j].GasPath()) continue;
        double column=0;
        if (WetFace(i,a,left,0,0,column)==0.) return j;
    }
    return n;
}

// Area of the liquid intersection with a stationary wall. Estimate the
// interface direction on the fluid side: the one-sided slope spans dx,
// while the centred stencil spans 2 dx. A reflected ghost cell would
// halve the normal component and tilt the contact line.
double VolumeTransport::WetFace(std::size_t i,int axis,bool positive,double u,double v,double& column) const
{
    const double alpha=grid.cells[i].alpha;
    column=alpha;
    if (alpha==0 || alpha==1) return alpha;
    Plane plane;
    const auto& s=slots[i];
    bool basal=false;
    // Pokud je další vrstva plná, má dolní rozhraní v tomto sloupci
    // dobře určenou výšku. Rozdíl zaplnění se sousedem pak udává
    // přímo sklon. Diferenční odhad normály ze zaplnění ve směru Z
    // by se při dosedání blížil nule a předčasně smočil okraj stěny.
    const auto above=s.next[2];
    bool useHeight=c.experimentalContact && axis==2 && !positive && !grid.cells[i].flooded &&
        !s.face[2]->areaM2 && above<n && slots[above].face[2]->areaM2 &&
        grid.cells[above].alpha>=1.-1.e-12;
    for (int a=0;a<3;++a) {
        const auto l=s.prev[a],r=s.next[a];
        const bool hasLeft=l<n && s.face[a]->areaM2;
        const bool hasRight=r<n && slots[r].face[a]->areaM2;
        const double left=hasLeft ? grid.cells[l].alpha : alpha;
        const double right=hasRight ? grid.cells[r].alpha : alpha;
        if (useHeight && a!=2) {
            for (auto j:{hasLeft ? l : i,hasRight ? r : i})
                if (slots[j].face[2]->areaM2 || grid.cells[j].beta!=grid.cells[i].beta ||
                    grid.cells[slots[j].next[2]].alpha<1.-1.e-12) useHeight=false;
        }
        if (a==2 && !hasLeft && hasRight && !right) basal=true;
        plane.normal[a]=(left-right)*(hasLeft && hasRight ? 1. : 2.);
    }
    if (useHeight) plane.normal[2]=-2.;
    plane.fit(alpha);
    if (plane.flat) return basal && axis==2 && !positive ? 1. : alpha;
    // Clip to the actual intersection of the centred probe footprint
    // and this face. In reflected coordinates negative normals reverse
    // which end of each tangential interval is trimmed.
    const double normal=plane.normal[axis];
    const double a=plane.normal[(axis+1)%3],b=plane.normal[(axis+2)%3];
    const double cut=plane.cut-std::max(0.,a*u)-std::max(0.,b*v);
    const double width=std::abs(a)*(1-std::abs(u)),height=std::abs(b)*(1-std::abs(v));
    column=fraction(cut,width,height,std::abs(normal));
    return fraction(cut-(positive==(normal>0) ? std::abs(normal) : 0.),width,height,0);
}

// V konstantním proudu vzroste druhý centrální moment prvního řádu
// o C(1-C) na jednotku hmotnosti (v buňkách, C = |u| dt/dx).
// Zvýšení toku zezadu o q a snížení toku vpředu o q odečte 2q,
// aniž by posunulo těžiště. Korekce vychází z průměru obou toků.
// Pracovní pole speed drží rezervu dárce, deposit dočasně drží q.
void VolumeTransport::compactFlight(double ratio)
{
    for (int a=0;a<3;++a) {
        for (std::size_t i=0;i<n;++i) {
            auto& m=slots[i];
            const auto r=m.next[a],l=m.prev[a];
            if (!m.speed || r==n || l==n) continue;
            const double lo=m.flux[a],hi=slots[r].flux[a];
            if (!((lo>0 && hi>0) || (lo<0 && hi<0))) continue;
            const auto& donor=slots[lo>0 ? l : r];
            if (!donor.speed) continue;
            const double back=std::abs(lo>0 ? lo : hi),front=std::abs(lo>0 ? hi : lo);
            const auto* face=lo>0 ? m.face[a] : slots[r].face[a];
            const double courant=ratio*std::abs(face->speed);
            const double aperture=face->areaM2/(c.dx*c.dx);
            m.deposit=std::min({.25*(1.-courant)*(back+front),front,
                                back*donor.speed,courant*aperture*(1.-donor.fill)});
        }
        for (std::size_t i=0;i<n;++i) {
            auto& m=slots[i];
            if (!m.deposit) continue;
            m.flux[a]+=m.deposit;
            slots[m.next[a]].flux[a]-=m.deposit;
            m.deposit=0;
        }
    }
}

// A face belongs to its higher-index neighbour. Visit each donor once and
// reconstruct only mixed cells. A rigid velocity has zero axial derivative,
// so a periodic directional sweep preserves a full cell exactly.
StepResult VolumeTransport::sweep(double dt,int axis,const VolumeMotion& motion,VolumeStepObserver* observer)
{
    auto& report=grid.transport;
    const double ratio=dt/c.dx;
    for (std::size_t i=0;i<n;++i) {
        auto& s=slots[i];
        for (int a=0;a<3;++a) s.flux[a]=0;
        s.deposit=0;
        s.speed=0;
        s.fill=grid.cells[i].alpha;
    }
    for (std::size_t i=0;i<n;++i) {
        const auto& s=slots[i];
        const double alpha=s.fill;
        if (!alpha) continue;
        Plane plane;
        bool mist=false,correct=false;
        if (alpha<1) {
            double adjacent=0;
            for (int a=0;a<3;++a) {
                const auto l=s.prev[a],r=s.next[a];
                const double left=(l<n && (periodic || s.face[a]->areaM2)) ? slots[l].fill : alpha;
                const double right=(r<n && (periodic || slots[r].face[a]->areaM2)) ? slots[r].fill : alpha;
                plane.normal[a]=left-right;
                if (c.experimentalFlight) {
                    if (l<n && s.face[a]->areaM2) adjacent=std::max(adjacent,left);
                    if (r<n && slots[r].face[a]->areaM2) adjacent=std::max(adjacent,right);
                }
            }
            // Kapka nebo list tenčí než jedna buňka může mít dvě rozhraní.
            // Jedna rovina pak střídavě uvolňuje celý pás nebo nic, takže
            // těžiště předbíhá rychlost. Bez opory o dno a bez dvojice
            // s více než jednou náplní neseme podíl α každým tokem.
            mist=c.experimentalFlight && !periodic && s.prev[2]<n && s.face[2]->areaM2 && alpha+adjacent<=1.;
            // Pro samostatné kapky musí být oba dárci i jejich okolí
            // pod prahem zaplnění. Rychlost ani tvar listu tím neměníme.
            correct=mist && c.experimentalCompact && (!c.experimentalIsolated || (alpha<.1 && adjacent<.1));
            if (mist) plane.flat=true;
            else plane.fit(alpha);
        }
        double flow=0;
        if (periodic) {
            const Point3 p{double(i%c.nx)+.5,double(i/c.nx%c.ny)+.5,double(i/c.nx/c.ny)+.5};
            const auto u=prescribed(motion,c.origin+p*c.dx);
            flow=axis==0 ? u.x : axis==1 ? u.y : u.z;
        }
        const double capacity=grid.cells[i].beta;
        double outgoing=0;
        double* transfers[6];
        int used=0;
        for (int a=0;a<3;++a) {
            if (periodic && a!=axis) continue;
            for (int side:{-1,1}) {
                const auto j=side<0 ? i : s.next[a];
                if (j==n || (!periodic && !slots[j].face[a]->areaM2)) continue;
                double width=side*ratio*(periodic ? flow : slots[j].face[a]->speed);
                if (!std::isfinite(width)) return {StepStatus::Invalid,"invalid motion",c.id,i};
                if (width<=0) continue;
                if (width>c.cfl*(1.+1e-8))
                    return {StepStatus::RetrySmallerDt,"transport CFL",c.id,i,dt*c.cfl/width};
                // V oříznuté buňce je šířka přeneseného pásu poměrem
                // objemu prošlého volným průřezem k dostupnému objemu.
                if (c.experimentalCuts) {
                    width*=slots[j].face[a]->areaM2/(c.dx*c.dx*capacity);
                    if (width>1.) return {StepStatus::RetrySmallerDt,"Průtok přesahuje objem buňky",c.id,i,.5*dt};
                }
                report.maxCourant=std::max(report.maxCourant,width);
                double amount=alpha==1 ? width : plane.slab(alpha,a,side>0,width);
                // Izolovaná příměs ve vzduchu nemá jedno souvislé rozhraní.
                // Při pádu přes obě otevřené stěny ji nenecháme uváznout
                // na horním okraji buňky. Tok dál podléhá oběma omezením.
                if (!mist && c.experimentalSpray && !periodic && a==2 && side<0 && amount<alpha*width &&
                    alpha<.1 && s.next[2]<n && slots[s.next[2]].face[2]->areaM2 &&
                    s.face[2]->speed<0 && slots[s.next[2]].face[2]->speed<0) {
                    bool detached=true;
                    for (int h=0;h<3 && detached;++h) {
                        const auto l=s.prev[h],r=s.next[h];
                        if ((l<n && s.face[h]->areaM2 && slots[l].fill>=.1) ||
                            (r<n && slots[r].face[h]->areaM2 && slots[r].fill>=.1))
                            detached=false;
                    }
                    if (detached) amount=alpha*width;
                }
                if (!(amount>=0 && amount<=width*(1.+1.e-12)))
                    return {StepStatus::Invalid,"invalid plane volume",c.id,i};
                amount*=capacity;
                slots[j].flux[a]=side*amount;
                transfers[used++]=&slots[j].flux[a];
                outgoing+=amount;
            }
        }
        // Každý odtok může být navýšen nejvýše jednou. Rozdělit
        // rezervu poměrně ve všech směrech před omezením příjemcem.
        if (correct && capacity==1. && outgoing>0 && outgoing<alpha)
            slots[i].speed=std::min(1.,(alpha-outgoing)/outgoing);
        // Corner slabs can overlap in an unsplit three-dimensional step.
        if (outgoing>alpha*capacity) {
            ++report.limited;
            for (int t=0;t<used;++t) *transfers[t]*=alpha*capacity/outgoing;
        }
    }
    if (c.experimentalCompact) {
        compactFlight(ratio);
        // Poslední přenos končí na povrchu dna. Ze středu dárce
        // zbývá půl buňky a volná část dolní buňky. Zrychlení u mělkého
        // řezu nepřekročí dostupnou zásobu po korekci ostatních toků.
        if (c.experimentalCapture) for (std::size_t i=0;i<n;++i) {
            auto& s=slots[i];
            const auto l=s.prev[2];
            if (s.flux[2]>=0 || !grid.Sparse(i) || !grid.Sparse(l) || slots[l].face[2]->areaM2) continue;
            const double distance=.5+grid.cells[l].beta;
            if (distance>=1.) s.flux[2]/=distance;
            else {
                double spare=s.fill*grid.cells[i].beta;
                for (int a=0;a<3;++a) {
                    if (a!=2) spare+=std::min(0.,s.flux[a]);
                    if (s.next[a]<n) spare-=std::max(0.,slots[s.next[a]].flux[a]);
                }
                s.flux[2]=std::max(s.flux[2]/distance,-std::max(0.,spare));
            }
        }
        std::fill_n(revisit.get(),n,1);
    }
    // Reduce incoming transfers at saturated recipients, including the
    // matching donor debit. Alternate order to propagate back-pressure.
    for (int pass=0;;++pass) {
        bool changed=false;
        for (std::size_t k=0;k<n;++k) {
            const auto i=(pass&1) ? n-1-k : k;
            // Po prvním průchodu se mohou změnit pouze oba konce
            // omezených toků. Pořadí i limit průchodů zůstávají stejné.
            if (revisit) {
                if (!revisit[i]) continue;
                revisit[i]=0;
            }
            auto& s=slots[i];
            double incoming=0,outgoing=0;
            for (int a=0;a<3;++a) {
                const auto j=s.next[a];
                const double l=s.flux[a], r=j==n ? 0 : slots[j].flux[a];
                incoming+=std::max(0.,l)+std::max(0.,-r);
                outgoing+=std::max(0.,-l)+std::max(0.,r);
            }
            const auto& cell=grid.cells[i];
            if (!cell.beta) continue;
            const double room=(1-cell.alpha)*cell.beta+outgoing;
            if (incoming>room+2e-14*cell.beta) {
                const double factor=room/incoming;
                for (int a=0;a<3;++a) {
                    const auto j=s.next[a];
                    if (s.flux[a]>0) {
                        s.flux[a]*=factor;
                        if (revisit) revisit[s.prev[a]]=1;
                    }
                    if (j<n && slots[j].flux[a]<0) {
                        slots[j].flux[a]*=factor;
                        if (revisit) revisit[j]=1;
                    }
                }
                if (revisit) revisit[i]=1;
                changed=true;
                ++report.limited;
            }
            const double remainder=cell.alpha*cell.beta-outgoing;
            if (remainder< -1.e-12) return {StepStatus::Invalid,"donor overdraft",c.id,i};
            if (remainder<0) report.roundoffM3-=remainder*c.dx*c.dx*c.dx;
            s.fill=(std::max(0.,remainder)+incoming)/cell.beta;
        }
        if (!changed) break;
        // A chain of full cells can span the entire channel. Give it at
        // least one propagation pass per cell along the longest dimension.
        const int limit=std::clamp(std::max({c.nx,c.ny,c.nz}),64,1024);
        if (pass+1>=limit) return {StepStatus::RetrySmallerDt,"capacity iteration limit",c.id,0,.5*dt};
    }
    if (observer) observer->ObserveTransfer(grid,*this);
    return storeFill();
}

double VolumeTransport::ThroughM3(MacAxis axis,int i,int j,int k) const
{
    const auto* cell=grid.Cell(i,j,k);
    if (!cell || unsigned(axis)>2) return 0.;
    return slots[cell-grid.cells.get()].flux[int(axis)]*c.dx*c.dx*c.dx*c.experimentalYScale;
}

StepResult VolumeTransport::storeFill(bool rigid)
{
    auto& report=grid.transport;
    const double cube=c.dx*c.dx*c.dx;
    for (std::size_t i=0;i<n;++i) {
        auto& value=slots[i].fill;
        if (!(value>=-1.e-12 && value<=1+1.e-12))
            return {StepStatus::Invalid,"unbounded transport",c.id,i};
        const double bounded=std::clamp(value,0.,1.);
        report.roundoffM3+=std::abs(value-bounded)*cube*grid.cells[i].beta;
        value=bounded;
        report.minAlpha=std::min(report.minAlpha,value);
        report.maxAlpha=std::max(report.maxAlpha,value);
    }
    if (!periodic && !rigid) momentum();
    double sum=0,compensation=0;
    for (std::size_t i=0;i<n;++i) {
        const double alpha=slots[i].fill;
        auto& cell=grid.cells[i];
        cell.alpha=alpha;
        if (!alpha) cell.pressurePa=0;
        if (periodic || alpha==1) cell.gasPa=0;
        if (periodic || alpha<.5) cell.sealsAir=cell.flooded=false;
        const double term=alpha*cell.beta-compensation;
        const double next=sum+term;
        compensation=(next-sum)-term;
        sum=next;
    }
    grid.volume=sum*cube;
    ++report.sweeps;
    report.maxVolumeErrorM3=std::max(report.maxVolumeErrorM3,std::abs(grid.volume-initial));
    if (c.material.MassKg(report.maxVolumeErrorM3)>std::max(1.e-9,1.e-6*c.material.MassKg(initial)))
        return {StepStatus::Invalid,"transport mass drift",c.id};
    return {};
}

// Each staggered control volume is composed of half of the two adjacent
// primal cells. The dual flux is the mean of their two signed fluxes.
// Outgoing mass cancels the constant part of the momentum flux.
// Use the same signed slope correction on both sides of each transfer.
void VolumeTransport::momentum()
{
    // Omezená lineární rekonstrukce normálové rychlosti v horizontálním
    // proudu. U nízké překážky navíc přenášíme svislou složku do stran.
    // Vyprazdňující se dvojice s méně než polovinou vody zůstávají
    // u prvního řádu, aby korekce nebyla dělena mizející hmotností.
    const bool rim=c.CoarseRim();
    const auto slope=[&](std::size_t j,int a,int b) {
        if (j>=n) return 0.;
        const auto& s=slots[j];
        const auto m=s.prev[b],p=s.next[b];
        if (m>=n || p>=n || !s.face[a]->areaM2 || s.fill+slots[s.prev[a]].fill<1. ||
            !slots[m].face[a]->areaM2 || !slots[p].face[a]->areaM2) return 0.;
        const double v=s.face[a]->speed;
        const double d=v-slots[m].face[a]->speed,e=slots[p].face[a]->speed-v;
        if (a!=b) {
            // Minmod na příčném řezu svislé rychlosti. Prázdná mezera
            // pod proudem nesmí získat rychlost z hladiny nad ní.
            if (grid.cells[s.prev[a]].alpha<1.-1.e-12 || d*e<=0.) return 0.;
            return .5*std::copysign(std::min(std::abs(d),std::abs(e)),d);
        }
        // Omezovač MC jen pro rozbíhající se proud. Při stlačení
        // ponecháme stabilnější přenos rychlosti z přitékající vody.
        if (!(d>0 && e>0)) return 0.;
        return .5*std::min({2*d,2*e,.5*(d+e)});
    };
    for (int a=0;a<3;++a) {
        for (std::size_t i=0;i<n;++i) {
            auto& s=slots[i];
            s.speed=0;
            if (!s.face[a]->areaM2) continue;
            const auto& left=slots[s.prev[a]];
            // Při pádu řídkých kapek sdílená stěna nese svislou rychlost
            // letu. Film pod ní se svisle nepohybuje. Jeho hmotnost ani
            // tečné přítoky proto nesmějí zpomalovat další dopadající vodu.
            const bool falling=c.experimentalCapture && a==2 &&
                !left.face[2]->areaM2 && grid.Sparse(i) && grid.Sparse(s.prev[a])
                && s.face[a]->speed<=0;
            const double mass=s.fill*grid.cells[i].beta+(falling ? 0. : left.fill*grid.cells[s.prev[a]].beta);
            if (!mass && !falling) continue;
            const double u=s.face[a]->speed;
            double change=0, received=0;
            for (int b=0;b<3;++b) {
                const auto l=s.prev[b],r=s.next[b];
                const bool reconstruct=(c.experimentalImpact && a==b && a!=2) ||
                    (rim && a==2 && b!=2);
                const double incoming=s.flux[b]+(falling ? 0. : left.flux[b]);
                if (l<n && incoming>0) {
                    received+=incoming;
                    change+=incoming*(slots[l].face[a]->speed+(reconstruct ? slope(l,a,b) : 0.)-u);
                }
                else if (reconstruct && incoming<0) change-=incoming*slope(i,a,b);
                // At the high wall the outer normal face has no slot,
                // but the inner half of the dual flux still exists.
                if (r<n || a==b) {
                    const double back=(r<n ? slots[r].flux[b] : 0.)+(falling ? 0. : slots[left.next[b]].flux[b]);
                    if (back<0) {
                        received-=back;
                        change-=back*((r<n ? slots[r].face[a]->speed-(reconstruct ? slope(r,a,b) : 0.) : 0.)-u);
                    }
                    else if (reconstruct && back>0) change-=back*slope(i,a,b);
                }
            }
            // In a nearly emptied cell roundoff in old-outgoing can be
            // larger than the arriving droplet. Bound the mass denominator.
            s.speed=mass ? u+change/std::max(received,mass) : 0.;
            // Dopad řídké vody pod prahem tlakové projekce. Pouze
            // přijatý tok po obou omezeních. Při oddělené rychlosti
            // odevzdá celý tok svoji hybnost. Původní postup zastaví
            // i polovinu hmoty, která zůstala v duálním objemu.
            if (c.experimentalDeposition && a==2 && !left.face[2]->areaM2 &&
                s.flux[2]<0 && grid.Sparse(i) && grid.Sparse(s.prev[2])) {
                const double landed=-s.flux[2];
                const double normal=std::min(0.,s.speed);
                if (!falling) s.speed-=normal*landed/mass;
                const double impulse=-.5*landed*(u+(falling ? u : normal))*c.dx*c.material.DensityKgM3();
                slots[s.prev[2]].deposit=impulse;
                grid.transport.depositedNs+=impulse*c.dx*c.dx;
            }
        }
        for (std::size_t i=0;i<n;++i) slots[i].face[a]->speed=slots[i].speed;
    }
}

// Explicit kinematic viscosity. Pairwise exchange uses the smaller wet
// dual mass, giving equal and opposite impulses with free slip at walls.
void VolumeTransport::diffuse(double dt)
{
    const double coefficient=c.material.KinematicViscosityM2s()*dt/(c.dx*c.dx);
    if (!coefficient) return;
    const double invY=1./c.experimentalYScale;
    const double diffusion[]={coefficient,coefficient*(invY*invY),coefficient};
    for (int a=0;a<3;++a) {
        for (std::size_t i=0;i<n;++i) {
            auto& s=slots[i];
            s.speed=s.face[a]->speed;
            s.fill=s.face[a]->areaM2 ? grid.cells[i].alpha*grid.cells[i].beta+
                grid.cells[s.prev[a]].alpha*grid.cells[s.prev[a]].beta : 0.;
        }
        for (std::size_t i=0;i<n;++i) {
            auto& s=slots[i];
            if (!s.fill) continue;
            for (int b=0;b<3;++b) {
                const auto j=s.next[b];
                if (j==n || !slots[j].fill || !slots[j].face[b]->areaM2) continue;
                auto& r=slots[j];
                const double aperture=c.experimentalCuts ? slots[j].face[b]->areaM2/(c.dx*c.dx) : 1.;
                const double impulse=diffusion[b]*std::min(s.fill,r.fill)*(r.face[a]->speed-s.face[a]->speed)*aperture;
                s.speed+=impulse/s.fill;
                r.speed-=impulse/r.fill;
            }
        }
        for (std::size_t i=0;i<n;++i) slots[i].face[a]->speed=slots[i].speed;
    }
}

namespace {
// Convex intersection of a rotated unit square with the unit grid cell.
// Work relative to the target cell to avoid cancellation at large offsets.
struct Vertex { double x,y; };
double overlap(double x,double y,double cs,double sn)
{
    Vertex p[2][12]{};
    p[0][0]={x,y};
    p[0][1]={x+cs,y+sn};
    p[0][2]={x+cs-sn,y+sn+cs};
    p[0][3]={x-sn,y+cs};
    int count=4;
    for (int side=0;side<4;++side) {
        const auto distance=[side](Vertex v) {
            return side==0 ? v.x : side==1 ? 1-v.x : side==2 ? v.y : 1-v.y;
        };
        auto* in=p[side%2];
        auto* out=p[1-side%2];
        int size=0;
        Vertex a=in[count-1];
        double da=distance(a);
        for (int j=0;j<count;++j) {
            const Vertex b=in[j];
            const double db=distance(b);
            if ((da<0 && db>0) || (da>0 && db<0)) {
                const double t=da/(da-db);
                out[size++]={a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
            }
            if (db>=0) out[size++]=b;
            a=b;
            da=db;
        }
        if (size<3) return 0;
        count=size;
    }
    const auto* v=p[0];
    double twice=0;
    for (int j=1;j+1<count;++j)
        twice+=(v[j].x-v[0].x)*(v[j+1].y-v[0].y)-(v[j].y-v[0].y)*(v[j+1].x-v[0].x);
    return .5*std::abs(twice);
}
}

// A free parcel is eligible only when every wet face has the same
// velocity, with no solid or impending contact in its path.
bool VolumeTransport::uniform(Point3& velocity)
{
    if (!unobstructed || !grid.volume) return false;
    bool first=true;
    double v[3]{};
    for (std::size_t i=0;i<n;++i) {
        if (!grid.cells[i].alpha) continue;
        const auto& s=slots[i];
        for (int a=0;a<3;++a) {
            const double u=s.face[a]->speed;
            if (first) v[a]=u;
            const auto l=s.prev[a],r=s.next[a];
            if (u!=v[a] || (r==n ? 0. : slots[r].face[a]->speed)!=u) return false;
            if (u && (l==n || r==n || (u<0 ? slots[l].prev[a]==n : slots[r].next[a]==n)))
                return false;
        }
        first=false;
    }
    velocity={v[0],v[1],v[2]};
    return v[0] || v[1] || v[2];
}

// Rigid transport has a closed flow map. Advect voxel parcels in material
// coordinates and integrate their intersections, without re-diffusing a
// previously rasterised interface. General deforming flows still use PLIC.
StepResult VolumeTransport::remap(double duration,double longest,const VolumeMotion& motion,bool& used)
{
    used=false;
    const auto w=motion.angularVelocity, v=motion.velocity;
    const double omega[]={w.x,w.y,w.z},speed[]={v.x,v.y,v.z};
    const int size[]={c.nx,c.ny,c.nz};
    const auto centre=motion.centre-c.origin;
    const double pivot[]={centre.x/c.dx,centre.y/c.dx,centre.z/c.dx};
    int axis=-1;
    for (int a=0;a<3;++a) if (omega[a]) {
        if (axis!=-1) return {};
        axis=a;
    }
    const int z=axis<0 ? 2 : axis,x=(z+1)%3,y=(z+2)%3;
    if (axis>=0 && (speed[x] || speed[y])) return {};
    if (grid.parcels && (axis!=grid.rotation || (axis>=0 &&
        (pivot[x]!=grid.pivot[x] || pivot[y]!=grid.pivot[y])))) grid.parcels.reset();

    double bound=std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)})/c.dx;
    if (axis>=0) {
        // Rotation velocities are discontinuous across a periodic seam.
        // Fall back to the local stencil when the orbit could cross one.
        const double radius=std::min({pivot[x],size[x]-pivot[x],pivot[y],size[y]-pivot[y]});
        if (!(radius>0)) return {};
        for (std::size_t i=0;i<n;++i) {
            if (!(grid.parcels ? grid.parcels[i] : grid.cells[i].alpha)) continue;
            const double pos[]={double(i%c.nx),double(i/c.nx%c.ny),double(i/c.nx/c.ny)};
            const double a=std::abs(pos[x]+.5-pivot[x])+.5,b=std::abs(pos[y]+.5-pivot[y])+.5;
            const double orbit=std::sqrt(a*a+b*b);
            if (orbit>radius) return {};
            bound=std::max(bound,orbit*std::abs(omega[z]));
        }
    }
    const double courant=bound*longest;
    if (!std::isfinite(courant)) return {StepStatus::Invalid,"invalid rigid motion",c.id};
    if (courant>c.cfl*(1.+1e-8))
        return {StepStatus::RetrySmallerDt,"rigid transport CFL",c.id,0,c.cfl/bound};
    if (!grid.parcels) {
        if (n*sizeof(double)>c.maxBytes-grid.budget.bytes)
            return {StepStatus::OutOfBudget,"material parcel field",c.id};
        grid.parcels.reset(new(std::nothrow) double[n]);
        if (!grid.parcels) return {StepStatus::OutOfBudget,"material parcels",c.id};
        for (std::size_t i=0;i<n;++i) grid.parcels[i]=grid.cells[i].alpha;
        std::fill_n(grid.shift,3,0.);
        std::copy_n(pivot,3,grid.pivot);
        grid.angle=0;
        grid.rotation=axis;
    }
    for (int a=0;a<3;++a) {
        grid.shift[a]=std::remainder(grid.shift[a]+speed[a]/c.dx*duration,size[a]);
        if (!std::isfinite(grid.shift[a])) return {StepStatus::Invalid,"parcel displacement",c.id};
    }
    grid.angle=std::remainder(grid.angle+omega[z]*duration,6.2831853071795864769);
    if (!std::isfinite(grid.angle)) return {StepStatus::Invalid,"parcel angle",c.id};
    const double cs=std::cos(grid.angle),sn=std::sin(grid.angle);
    const auto wrap=[](long long j,int length) { return std::size_t((j%length+length)%length); };
    const std::size_t stride[]={1,std::size_t(c.nx),std::size_t(c.nx)*c.ny};
    for (std::size_t i=0;i<n;++i) slots[i].fill=0;
    for (std::size_t i=0;i<n;++i) {
        const double alpha=grid.parcels[i];
        if (!alpha) continue;
        const double pos[]={double(i%c.nx),double(i/c.nx%c.ny),double(i/c.nx/c.ny)};
        double X=pos[x]+grid.shift[x],Y=pos[y]+grid.shift[y];
        const double Z=pos[z]+grid.shift[z];
        if (axis>=0) {
            X=pivot[x]+cs*(pos[x]-pivot[x])-sn*(pos[y]-pivot[y]);
            Y=pivot[y]+sn*(pos[x]-pivot[x])+cs*(pos[y]-pivot[y]);
        }
        const auto k=static_cast<long long>(std::floor(Z));
        const double f=Z-double(k);
        const auto imin=static_cast<long long>(std::floor(X+std::min(0.,cs)-std::max(0.,sn)));
        const auto jmin=static_cast<long long>(std::floor(Y+std::min(0.,cs)+std::min(0.,sn)));
        const int span=axis<0 ? 2 : 3;
        for (auto j=jmin;j<jmin+span;++j) for (auto h=imin;h<imin+span;++h) {
            const double area=axis<0 ?
                (h==imin ? 1-(X-double(imin)) : X-double(imin))*
                (j==jmin ? 1-(Y-double(jmin)) : Y-double(jmin)) :
                overlap(X-double(h),Y-double(j),cs,sn);
            if (area==0) continue;
            const auto base=wrap(h,size[x])*stride[x]+wrap(j,size[y])*stride[y];
            slots[base+wrap(k,size[z])*stride[z]].fill+=alpha*area*(1-f);
            if (f) slots[base+wrap(k+1,size[z])*stride[z]].fill+=alpha*area*f;
        }
    }
    ++grid.transport.remaps;
    grid.transport.maxCourant=std::max(grid.transport.maxCourant,courant);
    used=true;
    if (auto result=storeFill(true); !result) return result;
    if (!periodic) {
        for (std::size_t i=0;i<n;++i) for (int a=0;a<3;++a) {
            auto& s=slots[i];
            if (s.face[a]->areaM2)
                s.face[a]->speed=(s.fill || slots[s.prev[a]].fill) ? speed[a] : 0.;
        }
    }
    return {};
}

StepResult VolumeTransport::Prescribed(double start,const std::vector<double>& ends,const VolumeMotion& motion)
{
    double previous=start,longest=0;
    for (double t:ends) { longest=std::max(longest,t-previous); previous=t; }
    bool used=false;
    auto result=remap(previous-start,longest,motion,used);
    if (!result || used) return result;
    grid.parcels.reset();
    for (double t:ends) {
        for (int axis=0;axis<3;++axis) {
            if (auto status=sweep(t-start,axis,motion); !status) return status;
        }
        start=t;
    }
    return {};
}

// Na střídavé síti patří rychlosti dvě poloviny sousedních buněk.
// Rozdíl průřezů v příčném směru je průmět pevné plochy uvnitř buňky.
// U stěny přesně na síti jde o celý průřez. Symetrie není pevná stěna.
// Pro každou tečnou složku integrujeme du/dt = -K |u| u přesně při
// nezměněném zaplnění během dílčího kroku. Odpor nemůže obrátit směr.
void VolumeTransport::wallDrag(double dt)
{
    for (std::size_t i=0;i<n;++i) {
        auto& s=slots[i];
        for (int a=0;a<3;++a) {
            double& v=s.face[a]->speed;
            if (!v) continue;
            double surface=0., mass=0.;
            for (auto k:{i,s.prev[a]}) {
                const auto& r=slots[k];
                const auto& cell=grid.cells[k];
                mass+=cell.beta*cell.alpha;
                if (!cell.alpha) continue;
                for (int b=0;b<3;++b) {
                    if (a==b) continue;
                    const bool symmetry=c.symmetryLowY && b==1 && r.prev[b]==n;
                    const bool outside=r.prev[b]==n || r.next[b]==n;
                    const double drag=outside ? c.boundaryDrag : c.obstacleDrag;
                    const double hi=r.next[b]==n ? 0. : slots[r.next[b]].face[b]->areaM2;
                    const double lo=r.face[b]->areaM2;
                    const double scale=b==1 ? c.experimentalYScale : 1.;
                    if (!lo && !hi) {
                        // Jediná vrstva mezi dvěma nepropustnými plochami.
                        const double lower=symmetry ? 0. : r.prev[b]==n ? c.boundaryDrag : c.obstacleDrag;
                        const double upper=r.next[b]==n ? c.boundaryDrag : c.obstacleDrag;
                        surface+=cell.alpha*(lower+upper)/scale;
                    } else if (!symmetry) {
                        // Celá rovná svislá stěna má samostatně řešený
                        // normálový tlak. Pro tečný pohyb použijeme tření
                        // rovné stěny. U řezu zůstává odpor překážky.
                        const bool flat=c.CoarseRim() && !outside && b!=2 && cell.beta==1. &&
                            (!lo || !hi) && std::max(lo,hi)==c.dx*c.dx;
                        double resistance=drag;
                        if (flat) {
                            // Odhad smykového napětí hladké desky z místního
                            // Reynoldsova čísla. K = Cf / 2. Neřešíme zde
                            // profil mezní vrstvy ani přechod k turbulenci.
                            const double nu=c.material.KinematicViscosityM2s();
                            const double scaleA=a==1 ? c.experimentalYScale : 1.;
                            const double re=nu>0. ? std::max(1.,std::abs(v)*c.dx*scaleA*scaleA/nu) : 1.;
                            const double skin=nu>0. ? .037/std::pow(re,.2) : 0.;
                            resistance=std::min(drag,std::max(c.boundaryDrag,skin));
                        }
                        surface+=resistance*cell.alpha*std::abs(hi-lo)/(c.dx*c.dx*scale);
                    }
                }
            }
            if (mass>1.e-12) v/=1.+dt*std::abs(v)*surface/(mass*c.dx)*(a==1 ? c.experimentalYScale : 1.);
        }
    }
}

// Nad koncem svislé stěny se stoupajícímu proudu otevře boční průřez.
// Odhad ztráty při náhlém rozšíření, K = (1 - A1/A2)^2. A1 je svislý
// průřez, A2 jej rozšiřuje o nově dostupnou plochu do stran. Jde o
// místní aproximaci mísení, nikoli o vyřešenou turbulentní mezní vrstvu.
void VolumeTransport::edgeLoss(double dt)
{
    for (std::size_t i=0;i<n;++i) {
        const auto& s=slots[i];
        auto& face=*s.face[2];
        if (face.speed<=0 || !face.areaM2 || grid.Sparse(s.prev[2])) continue;
        const auto& lower=slots[s.prev[2]];
        double opening=0;
        for (int a=0;a<2;++a) {
            const double scale=a==1 ? c.experimentalYScale : 1.;
            const auto added=[a,scale](const Slot& above,const Slot& below) {
                return std::max(0.,above.face[a]->areaM2-below.face[a]->areaM2)/scale;
            };
            opening+=added(s,lower);
            if (s.next[a]<n) opening+=added(slots[s.next[a]],slots[lower.next[a]]);
        }
        if (!opening) continue;
        const double ratio=opening/(face.areaM2+opening);
        // Přesný krok pro dw/dt = -K w²/(2 dx). Hmota se nemění.
        face.speed/=1.+.5*ratio*ratio*dt*face.speed/c.dx;
    }
}

StepResult VolumeTransport::Step(double dt,VolumeStepObserver* observer)
{
    VolumeMotion motion;
    if (uniform(motion.velocity)) {
        bool used=false;
        auto result=remap(dt,dt,motion,used);
        if (!result || used) return result;
    }
    grid.parcels.reset();
    if (auto result=sweep(dt,-1,motion,observer); !result) return result;
    diffuse(dt);
    if (c.boundaryDrag || c.obstacleDrag) wallDrag(dt);
    if (c.experimentalEdgeLoss) edgeLoss(dt);
    double bound=0;
    for (int a=0;a<3;++a) {
        double largest=0;
        for (std::size_t i=0;i<n;++i) {
            const double speed=slots[i].face[a]->speed;
            if (!std::isfinite(speed)) return {StepStatus::Invalid,"momentum overflow",c.id,i};
            largest=std::max(largest,std::abs(speed));
        }
        bound+=largest;
    }
    grid.UpdateStepLimit(bound);
    return {};
}
}
