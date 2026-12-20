#include "FluidJenda/Volume3D.h"
#include "Advection.h"
#include <algorithm>
#include <limits>
#include <new>

namespace FluidJenda {
namespace {
constexpr std::size_t none=std::size_t(-1);

// Dimensionless symmetric Laplacian: an open water-water face contributes
// area/dx^2 to both rows. A free surface is half a cell from its wet centre.
struct Row {
    double link[6]{}, diagonal=0, flux=0;
    std::size_t root=none;
    std::size_t gasRoot=none;
    double opening=0;
    bool surface=false, cushion=false, seal=false;
    bool freeGap=false, closing=false;
};
struct Edge {
    double* speed;
    double area, gradient;
    std::size_t lo, hi;
};
struct Component {
    double sum=0, scale=0;
    std::size_t count=0;
};
struct GasLink {
    std::size_t water, pocket;
    double weight;
};

bool finiteVector(Point3 v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

double dot(const double* a,const double* b,std::size_t n)
{
    double sum=0;
    for (std::size_t i=0;i<n;++i) sum+=a[i]*b[i];
    return sum;
}
}

std::size_t MacGrid::WorkspacePerCell()
{
    return sizeof(Row)+sizeof(Component)+sizeof(std::size_t)+3*(sizeof(Edge)+sizeof(GasLink))+5*sizeof(double);
}

// A trial owns a private grid. Topology and work arrays are reused for all
// substeps of the interval. No writes reach a published snapshot.
class PressureProjection {
    MacGrid& grid;
    const VolumeConfig& c;
    ProjectionStats& stats;
    const std::size_t n, stride[3];
    std::unique_ptr<Row[]> rows;
    std::unique_ptr<Edge[]> edges;
    std::unique_ptr<GasLink[]> links;
    std::size_t linkCount=0, pockets=0;
    std::unique_ptr<Component[]> components;
    std::unique_ptr<std::size_t[]> indices;
    std::size_t activeCount=0;
    std::unique_ptr<double[]> work;
    double *pressure=nullptr,*rhs=nullptr,*residual=nullptr,*direction=nullptr,*image=nullptr;
    std::size_t last[3]{}, worst=none;
    double step=0, error=0;
    bool haveSources=false;
    bool freeSurface=false,settleTraces=false;

    bool active(std::size_t i) const
    {
        return freeSurface ? !grid.Sparse(i) : grid.cells[i].alpha>=1.;
    }

    StepResult retry(const char* reason) const
    {
        return {StepStatus::RetrySmallerDt,reason,c.id,worst,step*.5,error};
    }

    // A mixed cell can still vent air. Only a resolved, continuous liquid
    // barrier or a solid may seal a cavity. Allow the same roundoff as the
    // VOF capacity check. Give each gas component a *dry* pressure row.
    // The top layer connects to atmosphere. Reuse the idle BFS queue.
    std::size_t findGas(std::size_t i)
    {
        while (i!=none && indices[i]!=i) {
            const auto next=indices[i];
            i=indices[i]=next==none ? none : indices[next];
        }
        return i;
    }

    void joinGas(std::size_t lo,std::size_t hi)
    {
        auto x=findGas(lo),y=findGas(hi);
        if (x==y) return;
        if (x>y) std::swap(x,y);
        if (y!=none && active(y) && !active(x)) std::swap(x,y);
        indices[x]=y;
    }

    // Gas compliance in the units of the pressure matrix.
    double storage(std::size_t i) const
    {
        return grid.cells[i].beta*(1-grid.cells[i].alpha)*c.material.DensityKgM3()*c.dx*c.dx/(c.airBulkPa*step*step);
    }

    void cavities()
    {
        pockets=linkCount=0;
        if (!links) return;
        const auto top=n-stride[2];
        for (std::size_t i=0;i<n;++i) {
            const auto group=rows[i].gasRoot;
            if (group>=top) continue;
            if (rows[i].cushion) {
                ++pockets;
                continue;
            }
            auto& row=rows[group];
            // In cell units the storage term is V rho dx^2 / (K dt^2).
            // The previous pressure is averaged by gas volume on merger.
            const double capacity=storage(i);
            row.diagonal+=capacity;
            row.flux+=capacity*grid.cells[i].gasPa;
            if (group==i) ++pockets;
        }
        stats.maxPockets=std::max(stats.maxPockets,pockets);
        if (!pockets) return;
        for (std::size_t i=0;i<top;++i)
            if (rows[i].gasRoot==i && !active(i)) pressure[i]=rows[i].flux/rows[i].diagonal;
        for (std::size_t e=0;e<last[2];++e) {
            const auto& edge=edges[e];
            const bool left=active(edge.lo);
            if (left && active(edge.hi)) continue;
            const auto group=rows[left ? edge.hi : edge.lo].root;
            if (group>=top) continue;
            const double weight=edge.area*edge.gradient;
            rows[group].diagonal+=weight;
            links[linkCount++]={left ? edge.lo : edge.hi,group,weight};
        }
    }

    StepResult topology(const std::vector<VolumeSource>& sources,const VolumeTransport& transport)
    {
        const double area=c.dx*c.dx;
        const bool traceAir=links || (freeSurface && c.experimentalImpact);
        for (std::size_t i=0;i<n;++i) {
            const double alpha=grid.cells[i].alpha;
            if (!freeSurface && alpha!=0 && alpha!=1)
                return {StepStatus::Unsupported,"projection requires cell-aligned interfaces",c.id,i};
            pressure[i]=active(i) ? grid.cells[i].pressurePa : 0.;
            if (traceAir) indices[i]=i>=n-stride[2] ? none : i;
        }
        std::size_t count=0;
        for (int a=0;a<3;++a) {
            // y = s y', v = s v'. Divergence se nemění, při převodu
            // tlakového gradientu a zrychlení vzniknou dva faktory 1/s.
            const double stretch=a==1 ? c.experimentalYScale : 1.;
            const int nx=c.nx+(a==0), ny=c.ny+(a==1), nz=c.nz+(a==2);
            std::size_t f=0;
            for (int z=0;z<nz;++z) for (int y=0;y<ny;++y) for (int x=0;x<nx;++x,++f) {
                auto& face=grid.faces[a][f];
                if (face.wallSpeed!=0)
                    return {StepStatus::Unsupported,"moving wall",c.id,f};
                if (!face.areaM2) continue; // includes every outer face
                const std::size_t hi=(std::size_t(z)*c.ny+y)*c.nx+x,lo=hi-stride[a];
                const bool left=active(lo), right=active(hi);
                if (traceAir && grid.cells[lo].GasPath() && grid.cells[hi].GasPath())
                    joinGas(lo,hi);
                if (!left && !right) {
                    // A sub-voxel remnant stranded away from the face by
                    // PLIC can otherwise accelerate forever without flux.
                    const double trace=settleTraces ? 1.e-4 : 0.;
                    if (!freeSurface || (grid.cells[lo].alpha<=trace && grid.cells[hi].alpha<=trace)) face.speed=0;
                    else if (a==2) {
                        // The weight of a resting film below the liquid
                        // threshold is supported by its solid bottom.
                        const bool resting=(!face.speed || (settleTraces && face.speed<0)) && grid.cells[hi].alpha<=trace &&
                            !grid.faces[2][f-stride[2]].areaM2;
                        if (resting) face.speed=0;
                        else face.speed-=c.gravity*step;
                    }
                    continue;
                }
                const double fraction=face.areaM2/area;
                if (!(fraction>0)) return {StepStatus::Invalid,"face underflow",c.id,f};
                const double wet=grid.cells[left ? lo : hi].alpha;
                double gradient=(left && right ? 1. : 1./std::max(.1,wet-.5))/(stretch*stretch);
                if (c.experimentalMomentum) {
                    // Stejný duální objem jako při přenosu rychlosti. Po vynásobení
                    // hmotností musí každý tlak dávat sílu p A na obě protilehlé
                    // stěny, i když voda vyplňuje jen část sousedních buněk.
                    const auto& l=grid.cells[lo];
                    const auto& r=grid.cells[hi];
                    // U pevné stěny nemá krajní půlka buňky další volnou
                    // rychlost. Nese ji tedy také první otevřená stěna.
                    const auto axisStride=a==0 ? 1u : a==1 ? std::size_t(nx) : std::size_t(nx)*ny;
                    const double ml=grid.faces[a][f-axisStride].areaM2 ? .5 : 1.;
                    const double mr=grid.faces[a][f+axisStride].areaM2 ? .5 : 1.;
                    double mass=ml*l.alpha*l.beta+mr*r.alpha*r.beta;
                    if (c.experimentalCorners && (l.beta<1. || r.beta<1.)) {
                        // Svislou hranu poznáme podle změny průřezu v obou
                        // vodorovných osách. Okraj domény ani rovina symetrie
                        // nejsou druhým bokem překážky. Indexy jsou v síti
                        // buněk, každé pole stěn má jiný krok.
                        const auto portion=[&](std::size_t idx,double other,double beta,double regular) {
                            if (beta==1. || !other || other==face.areaM2) return regular*beta;
                            const auto i=idx%c.nx, j=idx/c.nx%c.ny;
                            if (!i || !j || i+1==std::size_t(c.nx) || j+1==std::size_t(c.ny)) return regular*beta;
                            const auto fx=idx+idx/c.nx, fy=idx+(idx/c.nx/c.ny)*c.nx;
                            const double sx=std::abs(grid.faces[0][fx].areaM2-grid.faces[0][fx+1].areaM2);
                            const double sy=std::abs(grid.faces[1][fy].areaM2-grid.faces[1][fy+c.nx].areaM2);
                            // U kvádru jsou délky pevné části v X a Y rovny
                            // V_s / S_x a V_s / S_y. Ponecháme původní dělení,
                            // pokud střed sloupce leží mimo půdorys překážky.
                            // Tím rozlišujeme řez jedním bokem od obtékání
                            // rohu i ve vrstvě protínající horní plochu.
                            const double solid=(1.-beta)*area;
                            if (!sx || !sy || 2.*solid<std::max(sx,sy)) {
                                // Na zaplavené vodorovné hraně má svislý
                                // průchozí sloupec dvě otevřené stěny. Každé
                                // připadne jeho polovina. Zbytek nad stupněm
                                // má jediný výstup a patří větší stěně.
                                if (a!=2 || !c.CoarseRim() || !grid.cells[idx].flooded)
                                    return regular*beta;
                                const double lateral=std::max(sx,sy);
                                const double sz=std::abs(face.areaM2-other);
                                if (!lateral || 2.*solid<std::max(lateral,sz)) return regular*beta;
                                const double through=std::min(face.areaM2,other)/area;
                                if (through>beta) return regular*beta;
                                return face.areaM2<other ? .5*through : beta-.5*through;
                            }
                            // Oba protilehlé otvory dostanou stejnou délku
                            // sloupce vody. Jejich objemy sečtené dávají β.
                            return beta*face.areaM2/(face.areaM2+other);
                        };
                        mass=l.alpha*portion(lo,grid.faces[a][f-axisStride].areaM2,l.beta,ml)
                            +r.alpha*portion(hi,grid.faces[a][f+axisStride].areaM2,r.beta,mr);
                    }
                    gradient=fraction/(mass*stretch*stretch);
                }
                edges[count++]={&face.speed,fraction,gradient,lo,hi};
                if (left) rows[lo].diagonal+=gradient*fraction;
                if (right) rows[hi].diagonal+=gradient*fraction;
                if (left && right) {
                    rows[lo].link[2*a+1]=fraction*gradient;
                    rows[hi].link[2*a]=fraction*gradient;
                } else rows[left ? lo : hi].surface=true;
            }
            last[a]=count;
        }

        for (const auto& source:sources) if (source.region==c.id) {
            const auto* cell=grid.Cell(source.i,source.j,source.k);
            if (!cell || !cell->alpha || !std::isfinite(source.flowM3s) ||
                !finiteVector(source.velocity))
                return {StepStatus::Invalid,"invalid source or dry target",c.id};
            const std::size_t i=cell-grid.cells.get();
            if (rows[i].flux!=0 || source.flowM3s==0)
                return {StepStatus::Invalid,"expected one nonzero source per cell",c.id,i};
            rows[i].flux=source.flowM3s;
            haveSources=true;
        }

        if (traceAir) for (std::size_t i=0;i<n;++i) {
            const auto& cell=grid.cells[i];
            if (!cell.beta || !cell.GasPath()) continue;
            const auto group=findGas(i);
            auto& row=rows[i];
            // Dolní rozhraní může postupovat volným objemem nad vodorovnou
            // stěnou. U uzavřené kapsy zůstává jedinou oporou tlak plynu.
            if (c.experimentalContact && (group==none || !links) && active(i) && !cell.flooded &&
                !grid.faces[2][i].areaM2 && i+stride[2]<n && active(i+stride[2]) &&
                grid.faces[2][i+stride[2]].areaM2>=area*(1.-1.e-12)) {
                double column=0;
                // U nerozlišené hrany může být tentýž sloupec otevřený i do
                // strany. Přes tento otvor už působí atmosférický tlak.
                // Nepředepisovat navíc volnou změnu objemu téže mezery.
                row.freeGap=!(c.CoarseRim() && row.surface) &&
                    transport.WetFace(i,2,false,0.,0.,column)==0.;
                if (row.freeGap) continue;
            }
            if (group==none) {
                // Skryté rozhraní v odvětrané smíšené buňce. Po aktivaci
                // posledního souseda nezmizí volný prostor uvnitř buňky.
                // Přibližná plocha (1-α) a vzdálenost α/2 v jednotkách dx.
                // Otevřená stěna k plynu už obdobný člen v řádku má.
                if (c.experimentalImpact && active(i) && !row.surface && !cell.flooded) {
                    row.opening=2*(1-cell.alpha)/cell.alpha;
                    row.diagonal+=row.opening;
                    row.surface=true;
                }
                continue;
            }
            if (!links) continue;
            if (!active(i)) row.root=group;
            if (!active(group)) row.gasRoot=group;
            else if (const auto seal=transport.WallGapSeal(i); seal<n) {
                // No separate gas row left. Treat each sealed wall column
                // as a local spring. Incoming water compresses its void
                // instead of stopping instantly at the cell boundary.
                row.gasRoot=i;
                rows[seal].seal=true;
                row.surface=row.cushion=true;
                row.diagonal+=storage(i);
            }
        }
        auto* queue=indices.get();
        for (std::size_t i=0;i<n;++i) {
            if (!active(i) || rows[i].root!=none) continue;
            std::size_t tail=1;
            queue[0]=i;
            rows[i].root=i;
            bool surface=false;
            auto& group=components[i];
            for (std::size_t h=0;h<tail;++h) {
                const auto j=queue[h];
                const Row& row=rows[j];
                surface|=row.surface;
                group.sum+=row.flux;
                group.scale+=std::abs(row.flux);
                for (int d=0;d<6;++d) if (row.link[d]) {
                    const auto k=(d&1) ? j+stride[d/2] : j-stride[d/2];
                    if (rows[k].root==none) { rows[k].root=i; queue[tail++]=k; }
                }
            }
            // A fixed interface cannot store a net inflow. In sealed pockets
            // this is also the compatibility condition on the Neumann RHS.
            if (!std::isfinite(group.scale) || std::abs(group.sum)>1.e-13*group.scale)
                return {surface ? StepStatus::Unsupported : StepStatus::Invalid,
                        "unbalanced component flow",c.id,i};
            ++stats.components;
            if (!surface) { ++stats.closed; group.count=tail; }
        }
        cavities();
        // Reuse the connectivity queue for liquid and one row per cavity.
        activeCount=0;
        for (std::size_t i=0;i<n;++i) if (active(i) || rows[i].diagonal) indices[activeCount++]=i;
        return {};
    }

    // Orthogonal projection off one constant mode per sealed component.
    // Applied to b to remove roundoff in cancelling face fluxes and to p
    // to select the zero-mean gauge. The final divergence uses original fluxes.
    void removeMean(double* v)
    {
        if (!stats.closed) return;
        for (std::size_t i=0;i<n;++i) if (components[i].count) components[i].sum=0;
        for (std::size_t i=0;i<n;++i) if (rows[i].root!=none)
            components[rows[i].root].sum+=v[i];
        for (std::size_t i=0;i<n;++i) if (components[i].count)
            components[i].sum/=double(components[i].count);
        for (std::size_t i=0;i<n;++i) if (rows[i].root!=none) {
            const auto& group=components[rows[i].root];
            if (group.count) v[i]-=group.sum;
        }
    }

    void multiply(const double* v)
    {
        for (std::size_t k=0;k<activeCount;++k) {
            const auto i=indices[k];
            const Row& row=rows[i];
            double value=row.diagonal*v[i];
            for (int a=0;a<3;++a) {
                if (row.link[2*a]) value-=row.link[2*a]*v[i-stride[a]];
                if (row.link[2*a+1]) value-=row.link[2*a+1]*v[i+stride[a]];
            }
            image[i]=value;
        }
        for (std::size_t k=0;k<linkCount;++k) {
            const auto& link=links[k];
            image[link.water]-=link.weight*v[link.pocket];
            image[link.pocket]-=link.weight*v[link.water];
        }
    }

    double trueError(double norm)
    {
        multiply(pressure);
        double total=0, peak=0;
        for (std::size_t k=0;k<activeCount;++k) {
            const auto i=indices[k];
            const double r=rhs[i]-image[i];
            residual[i]=r;
            total+=r*r;
            if (std::abs(r)>peak) { peak=std::abs(r); worst=i; }
        }
        return std::sqrt(total)/norm;
    }

    StepResult solve()
    {
        removeMean(rhs);
        const double norm=std::sqrt(dot(rhs,rhs,n));
        if (!std::isfinite(norm)) return {StepStatus::Invalid,"nonfinite RHS",c.id};
        if (!norm) {
            for (std::size_t i=0;i<n;++i) if (rhs[i]!=0)
                return {StepStatus::Invalid,"RHS norm underflow",c.id,i};
            std::fill_n(pressure,n,0.);
            error=trueError(1.); // absolute norm
            if (!(error<=c.pressureTolerance)) return retry("absolute residual");
            return {};
        }
        removeMean(pressure);
        error=trueError(norm);
        if (error<=c.pressureTolerance) return {};
        if (error>=1. || !std::isfinite(error)) {
            std::fill_n(pressure,n,0.);
            std::copy_n(rhs,n,residual);
            error=1.;
        }
        // Jacobi-preconditioned CG. The gauge is fixed again before every
        // acceptance test. Never accept on the recursive residual alone.
        double previous=0;
        for (int iteration=0;iteration<c.maxIterations;++iteration) {
            double rz=0;
            for (std::size_t k=0;k<activeCount;++k) {
                const auto i=indices[k];
                image[i]=rows[i].diagonal ? residual[i]/rows[i].diagonal : 0.;
                rz+=residual[i]*image[i];
            }
            if (!(rz>0 && std::isfinite(rz))) return retry("invalid preconditioned residual");
            const double beta=previous ? rz/previous : 0.;
            for (std::size_t k=0;k<activeCount;++k) {
                const auto i=indices[k];
                direction[i]=image[i]+beta*direction[i];
            }
            multiply(direction);
            double energy=0;
            for (std::size_t k=0;k<activeCount;++k) {
                const auto i=indices[k];
                energy+=direction[i]*image[i];
            }
            if (!(energy>0 && std::isfinite(energy))) return retry("nonpositive pressure curvature");
            const double rate=rz/energy;
            double square=0;
            for (std::size_t k=0;k<activeCount;++k) {
                const auto i=indices[k];
                pressure[i]+=rate*direction[i];
                residual[i]-=rate*image[i];
                square+=residual[i]*residual[i];
            }
            ++stats.iterations;
            previous=rz;
            if (std::sqrt(square)<=c.pressureTolerance*norm || iteration+1==c.maxIterations) {
                removeMean(pressure);
                error=trueError(norm);
                if (error<=c.pressureTolerance) return {};
                previous=0; // restart with the explicitly measured residual
            }
        }
        return retry("pressure iteration limit");
    }

    StepResult inject(const std::vector<VolumeSource>& sources)
    {
        // Reuse the three idle CG arrays for the change in cell velocity.
        double* change[]={residual,direction,image};
        for (auto* field:change) std::fill_n(field,n,0.);
        for (const auto& source:sources) if (source.region==c.id) {
            const int x=source.i,y=source.j,z=source.k;
            const auto* cell=grid.Cell(x,y,z);
            const auto i=static_cast<std::size_t>(cell-grid.cells.get());
            const auto mean=[&](MacAxis axis,int u,int v,int w) {
                return .5*grid.Face(axis,x,y,z)->speed+.5*grid.Face(axis,u,v,w)->speed;
            };
            const Point3 local{mean(MacAxis::X,x+1,y,z),mean(MacAxis::Y,x,y+1,z),
                               mean(MacAxis::Z,x,y,z+1)};
            const double volume=step*source.flowM3s;
            const double fraction=volume/(cell->beta*c.dx*c.dx*c.dx);
            if (!(std::abs(fraction)<=c.cfl)) {
                worst=i;
                return retry("source exceeds cell capacity");
            }
            const double mass=c.material.MassKg(volume);
            const Point3 velocity=mass>0 ? source.velocity : local;
            if (mass>0) {
                stats.injectedKg+=mass;
                const auto dv=(velocity-local)*fraction;
                residual[i]=dv.x;
                direction[i]=dv.y;
                image[i]=dv.z;
            } else stats.removedKg-=mass;
            stats.sourceImpulseNs=stats.sourceImpulseNs+velocity*mass;
            stats.sourceEnergyJ+=.5*mass*velocity.SquaredLength();
        }
        if (!finiteVector(stats.sourceImpulseNs) || !std::isfinite(stats.sourceEnergyJ) ||
            !std::isfinite(stats.injectedKg) || !std::isfinite(stats.removedKg))
            return {StepStatus::Invalid,"source accounting overflow",c.id};
        std::size_t e=0;
        for (int a=0;a<3;++a) for (;e<last[a];++e) {
            const Edge& edge=edges[e];
            *edge.speed+=.5*edge.gradient*(change[a][edge.lo]+change[a][edge.hi]);
        }
        return {};
    }

    // Překryv stopy odtržené vody s původní buňkou po pádu těžiště.
    // Tloušťka vrstvy nad suchou částí je v jednotkách dx. Rychlost
    // v ose Y je už ve výpočetních souřadnicích, stejně jako šířka.
    double landing(int x,int y,int z,double thickness,double down,double span) const
    {
        if (down<0) return 0.;
        const double distance=span*(1.-.5*std::clamp(thickness,0.,1.));
        const double speed=down+std::sqrt(down*down+2*c.gravity*c.dx*distance);
        if (!(speed>0)) return 0.;
        const double u=.5*(grid.Face(MacAxis::X,x,y,z)->speed+grid.Face(MacAxis::X,x+1,y,z)->speed);
        const double v=.5*(grid.Face(MacAxis::Y,x,y,z)->speed+grid.Face(MacAxis::Y,x,y+1,z)->speed);
        const auto overlap=[&](double velocity) {
            return std::max(0.,1.-2*distance*std::abs(velocity)/speed);
        };
        return overlap(u)*overlap(v);
    }

    // Dopad je známý až po omezení toků. Promítnout ho na stejnou
    // plochu jako ostatní členy, aniž bychom znovu započetli plyn.
    StepResult deposits(double time,const std::vector<WallProbe>& probes,const VolumeTransport& transport)
    {
        for (std::size_t q=0;q<probes.size();++q) {
            const auto& p=probes[q];
            if (p.region!=c.id || p.normal!=MacAxis::Z || p.intoFluid!=1) continue;
            double sum=0,weight=0,contact=0,newWet=0;
            for (int u=0;u<2;++u) for (int v=0;v<2;++v) {
                const double w=(u ? std::abs(p.u) : 1-std::abs(p.u))*
                               (v ? std::abs(p.v) : 1-std::abs(p.v));
                const int x=p.i+(p.u<0 ? -u : u),y=p.j+(p.v<0 ? -v : v);
                const auto* cell=grid.Cell(x,y,p.k);
                if (!w || !cell || !cell->beta || grid.Face(p.normal,x,y,p.k)->areaM2) continue;
                weight+=w;
                const auto idx=std::size_t(cell-grid.cells.get());
                sum+=w*transport.Deposit(idx);
                // Tlak vznikl před přenosem. U dříve suché plochy čekáme
                // na skutečně přijatý objem po omezení toků. Pouhé protnutí
                // předpovězené dráhy s deskou se jako náraz nezapočítá.
                if (rows[idx].freeGap) {
                    double column=0;
                    const double portion=cell->alpha>=1.-1.e-12 ? 1. :
                        transport.WetFace(idx,2,false,p.u-(p.u<0 ? -u : u),
                                                         p.v-(p.v<0 ? -v : v),column);
                    newWet+=w*portion;
                    if (rows[idx].closing && portion>0.) {
                        const double dp=pressure[idx]-pressure[idx+stride[2]];
                        const double wall=c.experimentalMomentum ? pressure[idx] : pressure[idx]+(cell->beta-.5)*dp;
                        contact+=w*portion*std::max(0.,wall);
                    }
                }
            }
            auto& out=stats.walls[q];
            const double impulse=(sum+step*contact)/weight;
            out.wetFraction+=newWet/weight;
            out.dropImpulsePaS+=sum/weight;
            out.impulsePaS+=impulse;
            out.pressurePa+=impulse/step;
            if (!(std::isfinite(out.impulsePaS) && std::isfinite(out.pressurePa)))
                return {StepStatus::Invalid,"Neplatný impuls kapek",c.id,q};
            if (out.pressurePa>out.peakPa) { out.peakPa=out.pressurePa; out.peakTime=time; }
        }
        return {};
    }

    // Sample the projected field *before* moving the interface. Recover
    // the wall value with dp/dn = rho g.n, using the next wet centre to
    // estimate the quadratic term. No extrapolation across an air gap.
    StepResult measure(double time,const std::vector<WallProbe>& probes,const VolumeTransport& transport)
    {
        for (std::size_t q=0;q<probes.size();++q) {
            const auto& p=probes[q];
            if (p.region!=c.id) continue;
            const int a=int(p.normal), sign=p.intoFluid;
            if (a<0 || a>=3 || (sign!=1 && sign!=-1) ||
                !(std::abs(p.u)<=.5 && std::abs(p.v)<=.5) || !grid.Cell(p.i,p.j,p.k))
                return {StepStatus::Invalid,"invalid wall probe",c.id,q};
            const double head=a==2 ? sign*c.material.HydrostaticPressurePa(c.dx,c.gravity) : 0.;
            double sum=0,weight=0,wet=0,raw=0,gas=0,film=0;
            for (int u=0;u<2;++u) for (int v=0;v<2;++v) {
                const double w=(u ? std::abs(p.u) : 1-std::abs(p.u))*
                               (v ? std::abs(p.v) : 1-std::abs(p.v));
                if (!w) continue;
                int pos[]={p.i,p.j,p.k};
                pos[(a+1)%3]+=p.u<0 ? -u : u;
                pos[(a+2)%3]+=p.v<0 ? -v : v;
                const auto* cell=grid.Cell(pos[0],pos[1],pos[2]);
                if (sign<0) ++pos[a];
                const auto* wall=grid.Face(p.normal,pos[0],pos[1],pos[2]);
                if (!cell || !cell->beta || !wall || wall->areaM2) {
                    if (!u && !v) return {StepStatus::Invalid,"probe requires solid face",c.id,q};
                    continue;
                }
                weight+=w;
                const auto idx=std::size_t(cell-grid.cells.get());
                const double du=p.u-(p.u<0 ? -u : u),dv=p.v-(p.v<0 ? -v : v);
                double column=0;
                // Stejná mez jako u GasPath. Jinak zbytek po zaokrouhlení
                // může zakrýt celou spodní stěnu již zaplněné buňky.
                const bool full=c.experimentalContact && a==2 && sign>0 && cell->alpha>=1.-1.e-12;
                const double area=full ? 1. : freeSurface ? transport.WetFace(idx,a,sign<0,du,dv,column) : double(active(idx));
                wet+=w*area;
                if (!active(idx)) {
                    if (freeSurface) gas+=w*pressure[idx];
                    // A sub-threshold basal film carries its own weight
                    // even if it has no liquid row in the projection.
                    if (freeSurface && cell->alpha>0 && head>0) {
                        const auto* above=grid.Cell(pos[0],pos[1],pos[2]+1);
                        if (!above || !above->alpha) {
                            sum+=w*head*cell->beta*std::min(column,area);
                            raw+=w*head*cell->alpha;
                        }
                    }
                    continue;
                }
                pos[a]+=sign;
                const auto* inner=grid.Face(p.normal,pos[0],pos[1],pos[2]);
                // Střed tlaku zůstává na původní síti. U rovinného
                // řezu je poloha stěny posunuta o pevnou část buňky.
                const double distance=c.experimentalCuts ? cell->beta-.5 : .5;
                double value=pressure[idx]+distance*head;
                bool covered=false;
                if (inner && inner->areaM2) {
                    const auto j=sign>0 ? idx+stride[a] : idx-stride[a];
                    covered=active(j);
                    if (c.experimentalMomentum) {
                        // První otevřená stěna již zrychluje celou krajní
                        // náplň. Další extrapolace by část započetla dvakrát.
                        value=pressure[idx];
                    } else if (active(j)) {
                        // Při zastavení sloupce nese i část mezi středem
                        // buňky a stěnou stejnou změnu normálové rychlosti.
                        const bool sheet=c.experimentalContact && a==2 && sign>0 && area==1.;
                        value+=(pressure[idx]-pressure[j]-head)*(sheet ? distance : .5*distance*distance);
                    }
                    else if (head>0 && cell->alpha<.6)
                        value=pressure[idx]+(cell->beta*cell->alpha-.1)*head;
                }
                sum+=w*area*value;
                // A liquid sheet can span the column before it touches the
                // wall. Transfer the unresolved normal reaction in proportion
                // to the liquid volume over the dry part of the footprint.
                // Use the mixed-cell pressure, without the head of a fictitious
                // water column across the gas gap. Pressure already carried
                // by the gas must not be added again as a film load.
                const auto group=rows[idx].gasRoot;
                const double gasPa=group==none ? 0. : pressure[group];
                gas+=w*(1-area)*gasPa;
                if (freeSurface && covered && column>area && !(c.experimentalContact && a==2 && sign>0)) {
                    // Jen vodorovná podlaha s odvětranou mezerou. Kapalina
                    // mimo stopu dál putuje skutečným tokem. Sonda nesmí
                    // měnit pole rychlostí ani tlak uzavřené kapsy.
                    const double support=c.experimentalSpray && a==2 && sign>0 &&
                        group==none && area<1. ? landing(pos[0],pos[1],p.k,
                            (column-area)/(1-area),-inner->speed,cell->beta) : 1.;
                    film+=w*(column-area)*support*(pressure[idx]-gasPa);
                }
                raw+=w*value;
            }
            auto& out=stats.walls[q];
            out.pressurePa=(sum+film+gas)/weight;
            out.gasImpulsePaS+=gas/weight*step;
            out.filmImpulsePaS+=film/weight*step;
            out.wetFraction=wet/weight;
            out.unweightedImpulsePaS+=raw/weight*step;
            out.impulsePaS+=out.pressurePa*step;
            if (!std::isfinite(out.impulsePaS) || !std::isfinite(out.unweightedImpulsePaS))
                return {StepStatus::Invalid,"wall impulse overflow",c.id,q};
            if (out.pressurePa>out.peakPa) { out.peakPa=out.pressurePa; out.peakTime=time; }
        }
        return {};
    }

    StepResult advance(double time,const std::vector<VolumeSource>& sources)
    {
        if (step>grid.dt*(1.+1.e-8))
            return {StepStatus::RetrySmallerDt,"velocity step limit",c.id,none,grid.dt};
        if (haveSources) {
            if (auto result=inject(sources); !result) return result;
        }
        // Outgoing flux is positive. Solve A p = (source - net flux)
        // * rho / (dt dx), with A = -dx^2 Laplacian on uncut cells.
        const double area=c.dx*c.dx, scale=step/(c.material.DensityKgM3()*c.dx);
        if (!(scale>0 && std::isfinite(scale))) return {StepStatus::Invalid,"pressure scale",c.id};
        std::fill_n(rhs,n,0.);
        for (std::size_t e=0;e<last[2];++e) {
            const Edge& edge=edges[e];
            if (e>=last[1]) *edge.speed-=step*c.gravity;
            const double flux=edge.area*(*edge.speed);
            rhs[edge.lo]-=flux;
            rhs[edge.hi]+=flux;
        }
        // V odvětrané mezeře odpovídá sbíhavost pohybu rozhraní.
        // Povolíme nejvýše zbývající objem za podkrok. Přebytek musí
        // zastavit tlaková projekce. Záporný tok v řádku je změna objemu
        // vzduchu, voda dál přechází jen přes otevřené stěny. Režim
        // nepřipouští zdroje, proto zde není vnější příspěvek do toku.
        if (c.experimentalContact) for (std::size_t k=0;k<activeCount;++k) {
            const auto i=indices[k];
            auto& row=rows[i];
            if (!row.freeGap || components[row.root].count) continue;
            const auto& cell=grid.cells[i];
            const double room=(1.-cell.alpha)*cell.beta*c.dx/step;
            row.closing=rhs[i]>=room;
            row.flux=-area*std::min(rhs[i],room);
        }
        if (pockets) for (std::size_t i=0;i<n;++i) {
            if (active(i) || rows[i].root>=n-stride[2]) continue;
            rows[rows[i].root].flux+=rhs[i]/scale;
        }
        for (std::size_t i=0;i<n;++i)
            rhs[i]=active(i) ? (rhs[i]+rows[i].flux/area)/scale : rows[i].flux;
        if (pockets) for (std::size_t i=0;i<n;++i)
            if (rows[i].cushion) rhs[i]+=storage(i)*grid.cells[i].gasPa;
        if (auto result=solve(); !result) return result;
        if (pockets) for (std::size_t i=0;i<n;++i) {
            if (rows[i].gasRoot==none) continue;
            if (!active(i)) pressure[i]=pressure[rows[i].gasRoot];
            else if (!rows[i].cushion) continue;
            stats.maxAbsGasPa=std::max(stats.maxAbsGasPa,std::abs(pressure[i]));
        }
        stats.residual=std::max(stats.residual,error);

        // Independent flux pass over the actual corrected velocities.
        std::fill_n(image,n,0.);
        double bound=0, speedSquared=0;
        std::size_t e=0;
        for (int a=0;a<3;++a) {
            double peak=0;
            for (;e<last[a];++e) {
                const Edge& edge=edges[e];
                *edge.speed-=scale*edge.gradient*(pressure[edge.hi]-pressure[edge.lo]);
                const double speed=*edge.speed;
                if (!std::isfinite(speed)) return {StepStatus::Invalid,"face overflow",c.id,e};
                peak=std::max(peak,std::abs(speed));
                image[edge.lo]+=edge.area*speed;
                image[edge.hi]-=edge.area*speed;
            }
            bound+=peak;
            if (a==1) peak*=c.experimentalYScale; // Fyzická mez, CFL výše zůstává na síti.
            speedSquared+=peak*peak;
        }
        grid.UpdateStepLimit(bound);
        if (!(step<=grid.dt*(1.+1.e-8)) || !std::isfinite(speedSquared))
            return {StepStatus::RetrySmallerDt,"corrected velocity step limit",c.id,none,grid.dt,error};
        const double speed=std::sqrt(speedSquared); // conservative bound from axis maxima
        if (speed>stats.peakSpeed) { stats.peakSpeed=speed; stats.peakTime=time; }
        for (std::size_t i=0;i<n;++i) if (active(i)) {
            const double compression=rows[i].cushion ?
                storage(i)*scale*(pressure[i]-grid.cells[i].gasPa) : 0.;
            // Tok k vnitřnímu rozhraní mění zaplnění, nikoli průtok
            // pevnou stěnou. Vodu stále přenášejí jen skutečné stěny.
            const double interfaceFlux=rows[i].opening*scale*pressure[i];
            const double mismatch=step*std::abs(image[i]+compression+interfaceFlux-rows[i].flux/area)/(grid.cells[i].beta*c.dx);
            if (!(mismatch<=c.divergenceTolerance))
                return {StepStatus::RetrySmallerDt,"divergence tolerance",c.id,i,step*.5,error};
            stats.maxDivergenceDt=std::max(stats.maxDivergenceDt,mismatch);
        }
        if (c.nz>=2) for (std::size_t i=0;i<stride[2];++i) {
            const auto above=i+stride[2];
            if (!grid.cells[i].alpha || !rows[i].link[5]) continue;
            const double wall=1.5*pressure[i]-.5*pressure[above];
            if (!std::isfinite(wall)) return {StepStatus::Invalid,"floor pressure overflow",c.id,i};
            if (!stats.hasFloor || wall<stats.minFloorPa) {
                stats.minFloorPa=wall;
                stats.minFloorTime=time;
            }
            if (!stats.hasFloor || wall>stats.maxFloorPa) {
                stats.maxFloorPa=wall;
                stats.maxFloorTime=time;
            }
            stats.hasFloor=true;
        }
        if (!stats.steps || step<stats.minDt) stats.minDt=step;
        stats.maxDt=std::max(stats.maxDt,step);
        ++stats.steps;
        return {};
    }

public:
    explicit PressureProjection(MacGrid& target)
        : grid(target),c(grid.config),stats(grid.stats),n(grid.budget.cells),
          stride{1,std::size_t(c.nx),std::size_t(c.nx)*c.ny} {}

    StepResult run(double start,const std::vector<double>& ends,const VolumeInputs& inputs)
    {
        const bool prescribed=inputs.mode==VolumeMode::Advection;
        freeSurface=inputs.mode==VolumeMode::FreeSurface;
        if (c.experimentalYScale!=1. && (!freeSurface || !inputs.sources.empty()))
            return {StepStatus::Unsupported,"Měřítko Y vyžaduje volnou hladinu bez zdrojů",c.id};
        if ((c.experimentalCuts || c.experimentalDeposition || c.boundaryDrag || c.obstacleDrag || c.experimentalFlight) && (!freeSurface || !inputs.sources.empty()))
            return {StepStatus::Unsupported,"Průřezy, výstřik, dopady a odpor stěn vyžadují volnou hladinu bez zdrojů",c.id};
        settleTraces=inputs.settleTraces;
        VolumeTransport transport(grid,prescribed);
        if (freeSurface || prescribed) {
            if (auto result=transport.Prepare(inputs.gates); !result) return result;
        }
        if (prescribed) {
            return transport.Prescribed(start,ends,inputs.motion);
        }
        const auto& sources=inputs.sources;
        rows.reset(new(std::nothrow) Row[n]);
        edges.reset(new(std::nothrow) Edge[3*n]);
        components.reset(new(std::nothrow) Component[n]);
        indices.reset(new(std::nothrow) std::size_t[n]);
        if (freeSurface && c.airBulkPa>0) {
            links.reset(new(std::nothrow) GasLink[3*n]);
            if (!links) return {StepStatus::OutOfBudget,"air pocket links",c.id};
        }
        work.reset(new(std::nothrow) double[5*n]{});
        if (!rows || !edges || !components || !work || !indices)
            return {StepStatus::OutOfBudget,"projection workspace",c.id};
        pressure=work.get();
        rhs=pressure+n;
        residual=rhs+n;
        direction=residual+n;
        image=direction+n;
        if (!freeSurface) {
            if (auto result=topology(sources,transport); !result) return result;
        }
        for (double end:ends) {
            step=end-start;
            if (freeSurface) {
                std::fill_n(rows.get(),n,Row{});
                std::fill_n(components.get(),n,Component{});
                stats.components=stats.closed=0;
                if (auto result=topology(sources,transport); !result) return result;
            }
            if (auto result=advance(end,sources); !result) return result;
            if (auto result=measure(end,inputs.walls,transport); !result) return result;
            if (freeSurface) {
                for (std::size_t i=0;i<n;++i) {
                    const auto group=rows[i].gasRoot;
                    grid.cells[i].gasPa=group==none ? 0. : pressure[group];
                    grid.cells[i].pressurePa=active(i) ? pressure[i] : 0.;
                    // Suppress nucleation by residuals without blocking
                    // lateral vent paths through mixed cells.
                    auto& cell=grid.cells[i];
                    cell.flooded=links && (cell.flooded || cell.alpha>=1.-1.e-12);
                    cell.sealsAir=rows[i].seal;
                }
                for (std::size_t k=0;k<linkCount;++k) {
                    const auto i=links[k].water;
                    if (rows[i].gasRoot==none) grid.cells[i].sealsAir=true;
                }
                if (auto result=transport.Step(step,inputs.observer); !result) return result;
                if (c.experimentalDeposition) {
                    if (auto result=deposits(end,inputs.walls,transport); !result) return result;
                }
                if (inputs.observer) inputs.observer->Observe(grid,start,end);
            }
            start=end;
        }
        if (!freeSurface) for (std::size_t i=0;i<n;++i) grid.cells[i].pressurePa=pressure[i];
        return {};
    }
};

StepResult DomainWorld::Project(const std::vector<double>& ends,const VolumeInputs& inputs,
                                VolumeState& next) const
{
    for (const auto& gate:inputs.gates) if (!current->Find(gate.region))
        return {StepStatus::Invalid,"unknown gate region",gate.region};
    for (const auto& source:inputs.sources) if (!current->Find(source.region))
        return {StepStatus::Invalid,"unknown source region",source.region};
    // Reserve room for all staged fields plus each sequentially used workspace.
    std::size_t available=limit-LiveBytes();
    for (const auto& base:current->grids) {
        const auto& b=base->budget;
        const auto solve=inputs.mode==VolumeMode::Advection ? 0 : b.projectionBytes;
        const auto move=inputs.mode==VolumeMode::Dynamics ? 0 : b.transportBytes;
        if (b.bytes>available || solve>available-b.bytes || move>available-b.bytes-solve)
            return {StepStatus::OutOfBudget,"trial fields and pressure workspace",base->config.id};
        available-=b.bytes;
    }
    StepResult summary;
    for (const auto& base:current->grids) {
        std::unique_ptr<MacGrid> grid(new MacGrid);
        grid->config=base->config;
        grid->budget=base->budget;
        grid->volume=base->volume;
        grid->dt=base->dt;
        const auto& b=grid->budget;
        grid->cells.reset(new(std::nothrow) VolumeCell[b.cells]);
        if (!grid->cells) return {StepStatus::OutOfBudget,"trial cells",grid->config.id};
        std::copy_n(base->cells.get(),b.cells,grid->cells.get());
        if (base->parcels && inputs.mode!=VolumeMode::Dynamics) {
            grid->parcels.reset(new(std::nothrow) double[b.cells]);
            if (!grid->parcels) return {StepStatus::OutOfBudget,"material parcels",grid->config.id};
            std::copy_n(base->parcels.get(),b.cells,grid->parcels.get());
            std::copy_n(base->shift,3,grid->shift);
            std::copy_n(base->pivot,3,grid->pivot);
            grid->angle=base->angle;
            grid->rotation=base->rotation;
        }
        for (int a=0;a<3;++a) {
            grid->faces[a].reset(new(std::nothrow) VolumeFace[b.faces[a]]);
            if (!grid->faces[a]) return {StepStatus::OutOfBudget,"trial faces",grid->config.id};
            std::copy_n(base->faces[a].get(),b.faces[a],grid->faces[a].get());
        }
        if (auto result=PressureProjection(*grid).run(current->time,ends,inputs); !result) return result;
        summary.residual=std::max(summary.residual,grid->stats.residual);
        const auto bytes=b.bytes+(grid->parcels ? b.cells*sizeof(double) : 0);
        used->fetch_add(bytes);
        next.grids.emplace_back(grid.release(),[account=used,bytes](const MacGrid* field) {
            delete field;
            account->fetch_sub(bytes);
        });
    }
    return summary;
}
}
