#include "FluidJenda/BodyTank.h"
#include <algorithm>
#include <cmath>
#include <utility>
namespace FluidJenda {
namespace {
constexpr double tankG=9.81,tankPi=3.141592653589793;
double sqTank(double x) { return x*x; }
double ballVolume(double r,double h)
{
    h=std::clamp(h,0.,2*r);
    return tankPi*h*h*(r-h/3);
}
Point3 tankCross(Point3 a,Point3 b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
bool insideRail(const TankSetup& c,double x)
{
    return x>=.08 && x<=c.pool.length-.08 && c.hullY>=.035 &&
           c.hullY<=c.pool.width-.035 &&
           (std::abs(c.hullY-c.y)>.035+c.side/2 || std::abs(x-c.x)>.08+c.side/2);
}
}

bool BodyTank::SphereLevel(const TankSetup& s,double z,double& result)
{
    const double r=s.radius,A=s.pool.length*s.pool.width,d=s.pool.depth;
    if (!(s.pool.length>0 && s.pool.width>0 && r>0 && z>=r && d>0 && s.rim>d &&
          A>tankPi*r*r && std::isfinite(r+A+z+d+s.rim))) return false;
    double lo=d,hi=d+ballVolume(r,2*r)/A;
    for (int j=0;j<52;++j) {
        const double mid=.5*(lo+hi);
        if ((mid-d)*A<ballVolume(r,mid-z+r)) lo=mid; else hi=mid;
    }
    if (!(hi<=s.rim)) return false;
    result=hi;
    return true;
}

double BodyTank::Potential(double z) const
{
    // Integral of the cap volume minus the uniform level correction.
    const double R=cfg.radius,d=cfg.pool.depth;
    double level=0;
    if (!SphereLevel(cfg,z,level)) return NAN;
    const double h=level-z+R,u=std::clamp(h,0.,2*R);
    const double integral=tankPi*u*u*u*(R/3-u/12)+std::max(0.,h-2*R)*ballVolume(R,2*R);
    return tankG*(mass*z+cfg.pool.fluid.DensityKgM3()*(integral-.5*area*sqTank(level-d)));
}

bool BodyTank::Measure(TankReading& r,const SurfaceWaves& f) const
{
    const double density=cfg.pool.fluid.DensityKgM3();
    r.waveJ=f.EnergyJ();
    r.totalJ=r.waveJ+.5*mass*r.v*r.v;
    if (cfg.sphere) {
        if (!SphereLevel(cfg,r.z,r.level)) return false;
        r.displaced=ballVolume(cfg.radius,r.level-r.z+cfg.radius);
        r.totalJ+=Potential(r.z);
    } else {
        double eta=0;
        for (std::size_t i=1;i<basis.size();++i) eta+=basis[i].lift*f.modes[i].height;
        const double deflection=eta-(r.z-(reference+cfg.height*.5-cfg.draft));
        const double immersion=cfg.draft+deflection*area/(area-cfg.side*cfg.side);
        if (!(immersion>0 && immersion<cfg.height && r.z>=cfg.height*.5)) return false;
        r.displaced=immersion*cfg.side*cfg.side+(cfg.hull?cfg.hullMass/density:0.);
        r.level=cfg.pool.depth+r.displaced/area;
        r.totalJ+=.5*spring*deflection*deflection;
        if (cfg.hull) r.totalJ+=.5*cfg.hullMass*r.hullSpeed*r.hullSpeed;
    }
    const double bound=f.AmplitudeBound();
    return r.level+bound<=cfg.rim && bound<.5*r.level && std::isfinite(r.totalJ+r.time+r.level)
        && std::abs(area*r.level-r.displaced-WaterVolume())<1.e-11;
}

bool BodyTank::Start(const TankSetup& c,const SurfaceWaves* initial)
{
    BodyTank t;
    const auto& p=c.pool;
    if (!t.waves.Reset(p)) return false;
    if (initial) {
        const auto& b=initial->Pool();
        if (!initial->Ready() || p.length!=b.length || p.width!=b.width || p.depth!=b.depth ||
            p.fluid!=b.fluid || p.modesX!=b.modesX || p.modesY!=b.modesY || p.tension!=b.tension) return false;
        t.waves=*initial;
    }
    const double a=c.side*c.side,rho=p.fluid.DensityKgM3(),pad=c.sphere?c.radius:c.side*.5;
    t.cfg=c;t.area=p.length*p.width;
    if (!(c.x>=pad && c.x<=p.length-pad && c.y>=pad && c.y<=p.width-pad &&
          pad>0 && c.side>0 && a<t.area && c.draft>0 && c.draft<c.height &&
          c.damper>=0 && c.rim>p.depth && std::isfinite(c.rim+c.offset+c.speed+c.damper+c.height))) return false;
    if (c.sphere && (c.hull || !(c.stoneDensity>rho && c.radius*2<p.depth && c.feedback))) return false;
    if (c.hull && !(insideRail(c,c.hullX) && c.feedback && c.hullMass>0 && c.resistance>=0 &&
                    std::isfinite(c.hullSpeed+c.resistance+c.hullMass))) return false;
    t.mass=c.sphere?c.stoneDensity*ballVolume(c.radius,2*c.radius):rho*a*c.draft;
    t.spring=rho*tankG*a*t.area/(t.area-a);
    t.reference=p.depth+(a*c.draft+(c.hull?c.hullMass/rho:0.))/t.area;
    t.state.z=(c.sphere?p.depth+c.radius:t.reference+.5*c.height-c.draft)+c.offset;
    t.state.v=c.speed;t.state.time=t.waves.Time();
    if (c.hull) {t.state.hullX=c.hullX;t.state.hullSpeed=c.hullSpeed;}
    t.basis.resize(t.waves.modes.size());
    for (std::size_t i=1;i<t.basis.size();++i) {
        const int x=int(i)%p.modesX,y=int(i)/p.modesX;
        const double kx=tankPi*x/p.length,ky=tankPi*y/p.width;
        auto& b=t.basis[i];
        b.lift=std::exp(-.5*(kx*kx+ky*ky)*sqTank(pad*.8))*std::cos(kx*c.x)*std::cos(ky*c.y);
        b.invMass=t.waves.modes[i].transfer/(rho*t.area*(x?.5:1.)*(y?.5:1.));
    }
    if (!(t.mass>0 && std::isfinite(t.mass+t.spring)) || !t.Measure(t.state,t.waves)) return false;
    double water=0,surge=0;
    for (std::size_t i=1;i<t.basis.size();++i) {
        const auto& m=t.waves.modes[i];
        water+=t.basis[i].lift*m.speed;
        if (c.hull) {
            const double kx=tankPi*(int(i)%p.modesX)/p.length,ky=tankPi*(int(i)/p.modesX)/p.width;
            surge-=kx*std::sin(kx*c.hullX)*std::cos(ky*c.hullY)*
                std::exp(-.5*(sqTank(kx*.045)+sqTank(ky*.024)))*m.speed/m.transfer;
        }
    }
    const double wet=c.sphere?std::clamp((t.state.level-t.state.z+c.radius)/c.radius,0.,1.):1.;
    const double boxVolume=t.state.displaced-(c.hull?c.hullMass/rho:0.);
    t.state.verticalForce=rho*tankG*boxVolume+c.damper*wet*(water-c.speed);
    if (c.hull) t.state.dragX=-c.resistance*(c.hullSpeed-surge);
    if (!std::isfinite(t.state.verticalForce+t.state.dragX)) return false;
    *this=std::move(t);
    return true;
}

bool BodyTank::Step(double dt,bool tow)
{
    if (!waves.Ready() || !(dt>0 && dt<=.01 && state.time+dt>state.time) ||
        (tow && (!cfg.hull || released))) return false;
    const auto& p=cfg.pool;
    const double half=.5*dt,rho=p.fluid.DensityKgM3();
    auto r=state;
    auto next=waves;
    // The two columns of the coupling operator are the footprint-averaged
    // vertical speed and the surface potential's horizontal derivative.
    // Apply its transpose to the impulses. Midpoint response is a 2x2 matrix.
    double eta=0,u=0,w=0,ll=0,ss=0,ls=0;
    auto ports=basis;
    for (std::size_t i=1;i<ports.size();++i) {
        const auto& m=waves.modes[i];
        auto& b=ports[i];
        if (cfg.hull) {
            const double kx=tankPi*(int(i)%p.modesX)/p.length,ky=tankPi*(int(i)/p.modesX)/p.width;
            b.surge=-kx*std::sin(kx*(r.hullX+half*r.hullSpeed))*std::cos(ky*cfg.hullY)*
                std::exp(-.5*(sqTank(kx*.045)+sqTank(ky*.024)))/m.transfer;
        }
        const double k=m.transfer*m.stiffness,den=1+dt*m.damping+half*half*k;
        const double mid=(m.speed-half*k*m.height)/den;
        const double scale=half*b.invMass/den;
        eta+=b.lift*m.height;
        u+=b.lift*mid; w+=b.surge*mid;
        ll+=scale*b.lift*b.lift; ss+=scale*b.surge*b.surge; ls+=scale*b.lift*b.surge;
        next.modes[i].speed=mid; // temporary free midpoint
    }
    double F=0,D=0,external=0,bed=0,midV=r.v,midX=r.hullSpeed,relative=0,slip=0;
    bool converged=false;
    for (int iter=0;iter<48;++iter) {
        // F is the upward dynamic force on the guide, D is positive water thrust.
        const double applied=cfg.feedback?F:0.;
        const double water=u-ll*applied+ls*D,flow=w-ls*applied+ss*D;
        midV=r.v+half*(F+external)/mass;
        bed=0;
        if (cfg.sphere && r.z+dt*midV<=cfg.radius) {
            const double limited=(cfg.radius-r.z)/dt;
            bed=mass*(limited-midV)/half;
            midV=limited;
        }
        midX=cfg.hull&&!tow?r.hullSpeed-half*D/cfg.hullMass:r.hullSpeed;
        relative=water-midV;slip=midX-flow;
        double force=0,ext=0;
        if (cfg.sphere) {
            const double end=std::max(cfg.radius,r.z+dt*midV);
            if (std::abs(end-r.z)>1.e-9) ext=(Potential(r.z)-Potential(end))/(end-r.z);
            else ext=tankG*(rho*r.displaced-mass);
            double level;
            if (!SphereLevel(cfg,.5*(end+r.z),level)) return false;
            const double wet=std::clamp((level-.5*(end+r.z)+cfg.radius)/cfg.radius,0.,1.);
            force=cfg.damper*wet*relative;
        } else {
            const double rest=reference+.5*cfg.height-cfg.draft;
            force=spring*(eta-(r.z-rest)+half*relative)+cfg.damper*relative;
        }
        const double thrust=cfg.hull?cfg.resistance*slip:0.;
        if (std::abs(F-force)+std::abs(D-thrust)+std::abs(external-ext)<1.e-11) {
            converged=true;break;
        }
        F=force;D=thrust;external=ext;
    }
    if (!converged || (cfg.sphere && (std::abs(dt*midV)>.5*cfg.radius ||
        std::abs(dt*r.v)>.5*cfg.radius))) return false;
    double damping=0;
    for (std::size_t i=1;i<ports.size();++i) {
        const auto& m=waves.modes[i];
        const auto& b=ports[i];
        auto& n=next.modes[i];
        const double den=1+dt*m.damping+half*half*m.transfer*m.stiffness;
        const double mid=n.speed+half*b.invMass*(b.surge*D-b.lift*(cfg.feedback?F:0.))/den;
        n.speed=2*mid-m.speed;
        n.height=m.height+dt*mid;
        damping+=dt*2*m.damping*mid*mid/b.invMass;
    }
    r.time=next.elapsed=state.time+dt;
    r.z+=dt*midV;r.v=2*midV-state.v;
    r.bedImpulse=0;r.resting=false;
    double loss=0;
    if (bed>0) {
        // Perfectly inelastic bed. Replace the midpoint constraint's rebound
        // by a stop, accounting for the full impulse and lost work.
        r.z=cfg.radius;
        r.bedImpulse=-mass*state.v-dt*(F+external);
        loss=.5*mass*state.v*state.v+(F+external)*(r.z-state.z);
        r.v=0;r.resting=true;
    }
    if (cfg.hull) {
        r.hullX+=dt*midX;
        r.hullSpeed=2*midX-state.hullSpeed;
        if (!insideRail(cfg,r.hullX) || std::abs(dt*midX)>.01) return false;
    }
    r.verticalForce=F+(cfg.sphere?external:0)+mass*tankG;
    r.dragX=-D;
    const double work=tow?dt*D*midX:0;
    r.driveWork+=work;
    r.viscousJ+=damping;
    const double contact=dt*((cfg.sphere?F*relative:cfg.damper*relative*relative)+D*slip);
    r.contactJ+=contact;r.bedLossJ+=loss;
    if (r.bedImpulse<0 || !Measure(r,next)) return false;
    r.workError=r.totalJ-state.totalJ-work+damping+contact+loss;
    r.impulseError=std::abs(mass*(r.v-state.v)-dt*(F+external)-r.bedImpulse);
    if (cfg.hull) r.impulseError+=std::abs(cfg.hullMass*(r.hullSpeed-state.hullSpeed)+(tow?0:dt*D));
    if (!std::isfinite(r.workError+r.impulseError+r.driveWork+r.contactJ) ||
        (cfg.feedback && (std::abs(r.workError)>std::max(1.e-12,1.e-6*state.totalJ) ||
                          r.impulseError>1.e-9 || loss< -1.e-12))) return false;
    waves=std::move(next);state=r;released=cfg.hull&&!tow;
    return true;
}

bool SetSubmergedBed(Flow& g,const std::vector<BedEdit>& changes,double rim)
{
    // Only a static connected component with no wet/dry transition. The
    // existing Flow solver owns subsequent motion. No transfer across dams.
    if (changes.empty() || g.nx<1 || g.ny<1 || g.cells.size()!=std::size_t(g.nx)*g.ny ||
        g.openEast || !g.westFlux.empty() || !g.westGhost.empty() || !g.sources.empty() ||
        !(g.dry>=0 && g.dx>0 && std::isfinite(g.dx+rim+g.dry))) return false;
    const auto first=changes.front().cell;
    if (first>=g.cells.size()) return false;
    const double level=g.cells[first].bed+g.cells[first].water.h;
    std::vector<std::size_t> queue{first};
    std::vector<bool> visited(g.cells.size());
    visited[first]=true;
    double sum=0;
    for (std::size_t j=0;j<queue.size();++j) {
        const auto i=queue[j];
        const auto& c=g.cells[i];
        if (c.solid || !(c.water.h>g.dry && c.water.qx==0 && c.water.qy==0 &&
            std::abs(c.bed+c.water.h-level)<1.e-12)) return false;
        sum+=c.water.h;
        const auto visit=[&](std::size_t neighbour,double sill) {
            if (g.cells[neighbour].solid || visited[neighbour]) return;
            if (sill<level) {
                visited[neighbour]=true;
                queue.push_back(neighbour);
            }
        };
        if (i%g.nx) visit(i-1,g.cells[i-1].east);
        if (i%g.nx+1<std::size_t(g.nx)) visit(i+1,c.east);
        if (i>=std::size_t(g.nx)) visit(i-g.nx,g.cells[i-g.nx].north);
        if (i+g.nx<g.cells.size()) visit(i+g.nx,c.north);
    }
    auto trial=g.cells;
    std::vector<bool> changed(g.cells.size());
    double rise=0;
    for (const auto& e:changes) {
        if (e.cell>=trial.size() || !visited[e.cell] || changed[e.cell] ||
            e.solid || !std::isfinite(e.elevation)) return false;
        changed[e.cell]=true;
        rise+=e.elevation-trial[e.cell].bed;
        trial[e.cell].bed=e.elevation;
    }
    const double after=level+rise/queue.size();
    if (!(after<=rim && std::isfinite(after))) return false;
    double remaining=0;
    for (auto i:queue) {
        auto& c=trial[i];
        c.water.h=after-c.bed;
        if (!(c.water.h>g.dry)) return false;
        remaining+=c.water.h;
        // A sill that opens or closes needs a transient spill solve.
        const auto stable=[&](double sill) {
            return std::isfinite(sill) && (sill<level)==(sill<after);
        };
        if ((i%g.nx && !stable(trial[i-1].east)) ||
            (i%g.nx+1<std::size_t(g.nx) && !stable(c.east)) ||
            (i>=std::size_t(g.nx) && !stable(trial[i-g.nx].north)) ||
            (i+g.nx<trial.size() && !stable(c.north))) return false;
    }
    if (!std::isfinite(sum+remaining) || std::abs(remaining-sum)>1.e-10*sum) return false;
    g.cells.swap(trial);
    return true;
}

bool SampleHull(const SurfaceWaves& field,double level,const FreeReading& pose,
                Point3 size,double damping,HullLoad& result)
{
    auto q=pose.rotation;
    if (!(size.x>0 && size.y>0 && size.z>0 && damping>=0 && q.Normalize() &&
          std::isfinite(damping+level+size.SquaredLength()+pose.velocity.SquaredLength()+
                        pose.omega.SquaredLength()+pose.centre.SquaredLength()))) return false;
    HullLoad r;
    const double area=size.x*size.y/16,rho=field.Pool().fluid.DensityKgM3();
    const auto axis=q.Rotate({0,0,1});
    if (axis.z<.7) return false;
    for (int i=0;i<16;++i) {
        const auto arm=q.Rotate({((i%4+.5)/4-.5)*size.x,((i/4+.5)/4-.5)*size.y,-size.z*.5});
        const auto foot=pose.centre+arm;
        WaveSample s;
        if (!field.Sample(foot.x,foot.y,s)) return false;
        const double wet=std::clamp((level+s.elevation-foot.z)/axis.z,0.,size.z);
        if (wet==0) continue;
        const auto lever=arm+axis*(.5*wet);
        const auto v=pose.velocity+tankCross(pose.omega,lever);
        const auto drag=(Point3{0,0,s.verticalSpeed}-v)*(damping*wet/(16*size.z));
        const auto f=Point3{0,0,rho*tankG*area*wet}+drag;
        r.volume+=area*wet;
        r.force=r.force+f;r.torque=r.torque+tankCross(lever,f);
        r.reaction=r.reaction-f;
        r.reactionMoment=r.reactionMoment-tankCross(pose.centre+lever,f);
        r.workRate+=v.x*f.x+v.y*f.y+v.z*f.z;
    }
    if (!std::isfinite(r.force.SquaredLength()+r.torque.SquaredLength()+r.volume+r.workRate+
                       r.reactionMoment.SquaredLength())) return false;
    result=r;
    return true;
}
}
