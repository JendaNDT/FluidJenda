#include "FluidJenda/Flow.h"
#include "FluidJenda/Observations.h"
#include "FluidJenda/SurfaceExchange.h"
#include "FluidJenda/Region.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <limits>
#include <string_view>

using namespace FluidJenda;
namespace {
void require(bool ok, const char* message)
{
    if (!ok) { std::cerr << "FAIL " << message << '\n'; std::exit(1); }
}
void near(double x, double expected, double tolerance, const char* message)
{
    if (!(std::abs(x-expected) <= tolerance)) {
        std::cerr << message << ": " << x << " expected " << expected << " +/- " << tolerance << '\n';
        std::exit(1);
    }
}
void channel(Flow& f)
{
    for (int y=0;y<f.ny;++y) for (int x=0;x<f.nx;++x)
        f.cells[y*f.nx+x].water.h = (f.nx>f.ny ? x<f.nx/2 : y<f.ny/2) ? 1 : 0;
}
void dryMomentum()
{
    for (double q:{-1.,1.}) for (bool y:{false,true}) {
        const State invalid{0,y?0:q,y?q:0};
        Flow f(2,2,1);
        f.cells[0].water.h=1;
        f.cells[2].water=invalid;
        require(!f.Step(.01) && f.badCell==2,"reject dry momentum at offending index");
        RejectedStep diag;
        require(!f.DiagnosticStep(.01,diag,true) && diag.failedCell==2,"reverse validation");
        require(f.time==0 && !f.steps && !f.evaluations && f.Volume()==1 &&
                f.cells[2].water.qx==invalid.qx && f.cells[2].water.qy==invalid.qy,"unchanged");
        require(!f.EditTerrain({{0,.5}},1) && f.cells[0].bed==0,"terrain guard");
        std::vector<double> rates{42};
        require(!f.Discharges(1,rates) && rates.size()==1 && rates[0]==42,"no partial rates");
        require(!ReadWaterBudget(f,1) && SampleFlow(f,{.5,1.5,0,0,0}).Status==WaterStatus::Invalid,
                "readers agree");
        std::size_t index=0;
        double height=0;
        require(!SurfaceExchange{}.Column(f,{.5,1.5,0},index,height),"invalid column");
        Region area;
        area.grid=std::make_unique<Flow>(f);
        require(area.Save().empty() && !area.ResizeGrid(false),"invalid import");
        Flow other(2,2,1);
        InterfaceTransfer receipt;
        receipt.forward=3;
        require(!other.StepCoupled(f,.01,receipt) && !f.StepCoupled(other,.01,receipt) &&
                receipt.forward==3 && !other.steps && !f.steps,"joined rollback");
        other.westGhost.resize(2);
        other.westGhost[1].water=invalid;
        require(!other.Step(.01) && other.badCell==2 && other.WestExchange().empty(),"ghost row");
        Flow channel(2,1,1);
        channel.cells[1].water=invalid;
        require(!channel.StepMuscl(.01) && !channel.steps && channel.badCell==1,"MUSCL validation");
    }
    Flow film(1,1,1);
    film.cells[0].water={film.dry*.5,film.dry,0};
    require(film.Step(.01) && film.cells[0].water.h==film.dry*.5 &&
            film.cells[0].water.qx==0,"positive film remains valid");
}
void breach()
{
    // Tests/Reference/porovnani.py, rows alternate A and B. MAE in mm and crossing times in s.
    const double reference[][4] = {
        {8.71903703219605, 0.9066140447758, 1.192690421628251, 1.5753388633171128},
        {4.012068765955621, 0.975542773049282, 1.1971519138658009, 1.7389538481049378},
        {6.03592383683537, 0.9651853050437692, 1.1865137262875753, 1.652188334543153},
        {2.0922532494283126, 0.9576931766339871, 1.1472494102840738, 1.8341445366150977},
        {3.9081058574084198, 0.9589038911470138, 1.1656381840060779, 1.7526153977631784},
        {1.0464282415545239, 0.9038453695022088, 1.1832579341142817, 1.88674425664023},
        {2.4047871027170538, 0.9246113828304081, 1.1718318166721473, 1.825151551906341},
        {0.5257067768480288, 0.8492918479723908, 1.1989087682180477, 1.9132133584355138},
    };
    double last[2] = {1000,1000};
    int row = 0;
    for (int n : {160,320,640,1280}) for (int b=0;b<=1;++b) {
        const double dx = 80./n;
        Flow f(n,1,dx);
        channel(f);
        const int right = n/2+n/20;
        double t[3]{}, prevH=0, minH=1, maxError=0, budget=0;
        const double thresholds[] = {0.02,0.10,0.20};
        while (f.time<2) {
            const double prevT = f.time;
            require(b ? f.StepMuscl(2) : f.Step(2), "step");
            const double h=(f.cells[right-1].water.h+f.cells[right].water.h)/2;
            for (int k=0;k<3;++k) if (prevH<thresholds[k] && thresholds[k]<=h && t[k]==0)
                t[k]=prevT+(f.time-prevT)*(thresholds[k]-prevH)/(h-prevH);
            prevH=h;
            for (auto c : f.cells) minH=std::min(minH,c.water.h);
            budget=std::max(budget,std::abs(f.Volume()/dx-40)); // unit width
        }
        double mean=0;
        for (int i=0;i<n;++i) {
            const double exact=std::clamp((2-((i+.5)*dx-40)/(2*std::sqrt(9.81)))/3,0.,1.);
            const double err=1000*std::abs(f.cells[i].water.h-exact*exact);
            mean+=err/n;
            maxError=std::max(maxError,err);
        }
        std::cout << std::setprecision(15) << n << (b ? " B " : " A ") << "MAE_mm " << mean << " max_mm " << maxError
                  << " min_h " << minH << " budget " << budget << " steps " << f.steps
                  << " eval " << f.evaluations << " crossings " << t[0] << " " << t[1] << " " << t[2] << '\n';
        near(mean,reference[row][0],0.001,"T05 Python");
        for (int k=0;k<3;++k) near(t[k],reference[row][k+1],.001,"T05a Python");
        require(mean<last[b] && (n!=640 || mean<5) && minH>=0 && budget<1e-10,"T05");
        last[b]=mean;
        ++row;
    }
}

void rotated()
{
    constexpr int n=160, m=4;
    Flow a(n,1,.5), x(n,m,.5), y(m,n,.5);
    channel(a); channel(x); channel(y);
    x.section=n/2;
    while (a.time<2) {
        require(x.Step(2) && a.Advance(x.time) && y.Advance(x.time),"rotated step");
        for (int j=0;j<m;++j) for (int i=0;i<n;++i) {
            State r=a.cells[i].water, u=x.cells[j*n+i].water, v=y.cells[i*m+j].water;
            near(u.h,r.h,1e-6,"x depth"); near(v.h,r.h,1e-6,"y depth");
            near(u.qx,r.qx,1e-6,"x flow"); near(v.qy,r.qx,1e-6,"y flow");
            near(u.qy,0,1e-6,"side y"); near(v.qx,0,1e-6,"side x");
        }
    }
    double v=0;
    for (int j=0;j<m;++j) for (int i=n/2;i<n;++i) v+=x.cells[j*n+i].water.h*.25;
    near(x.crossed,v,1e-9,"cross section");
}
void lakes()
{
    Flow f(12,7,.5);
    for (std::size_t i=0;i<f.cells.size();++i) {
        auto& c=f.cells[i];
        c.bed = 310.+static_cast<double>(i%8)*.16;
        c.water.h = std::max(0.,311.-c.bed);
    }
    const double v0=f.Volume();
    double drift=0, motion=0;
    while (f.time<600) {
        require(f.Step(600),"T01");
        for (auto c : f.cells) {
            const auto w=c.water;
            if (c.bed>=311) near(w.h,0,1e-12,"dry shore");
            else {
                drift=std::max(drift,std::abs(c.bed+w.h-311));
                motion=std::max(motion,std::hypot(w.qx,w.qy)/w.h);
            }
        }
    }
    near(f.Volume(),v0,1e-8,"T01 volume");
    require(drift<.001 && motion<.001,"T01 level and velocity");
    Flow wave(13,6,1);
    channel(wave);
    const double initial=wave.Volume();
    double budget=0;
    while (wave.time<600) {
        require(wave.Step(600),"T02");
        budget=std::max(budget,std::abs(wave.Volume()-initial));
        for (auto c:wave.cells) require(c.water.h>=0,"T02 positivity");
    }
    require(budget<=initial*.0001,"T02 conservation");
    std::cout << "T01 drift " << drift << " velocity " << motion << " T02 budget " << budget << '\n';
    Flow invalid(2,2,1);
    invalid.cells[2].water.qy=std::numeric_limits<double>::quiet_NaN();
    require(!invalid.Step(1) && invalid.time==0 && invalid.badCell==2,"bad value rollback");
}
void sources()
{
    constexpr double rain=.024/3600;
    for (double dry : {.00001,.0001,.001}) {
        Flow f(5,4,10);
        f.dry=dry;
        f.sources={{0,900,rain,rain}};
        require(f.Advance(12),"dry rain");
        near(f.Volume(),.16,1e-6,"T18");
        require(f.Advance(900),"rain");
        near(f.Volume(),12,.012,"T03");
        near(f.added,f.Volume(),1e-8,"rain budget");
    }
    for (double frame : {.037,.25}) {
        Flow f(6,4,5);
        f.sources={{0,30,0,4,1},{30,60,4,0,1}};
        while (f.time<60) require(f.Advance(std::min(60.,f.time+frame)),"T04 step");
        near(f.Volume(),120,.12,"T04");
        near(f.Volume(),f.added,1e-9,"inlet");
    }
    for (double fps : {30.,60.,120.}) {
        Flow f(4,4,1);
        f.sources={{.37,.83,1,1,3}};
        for (int i=1;i<=fps/2;++i) require(f.Advance(i/fps),"T19 before");
        near(f.Volume(),.13,1e-6,"T19 mid");
        Flow restored=f;
        for (int i=static_cast<int>(fps/2)+1;i<=fps;++i) require(f.Advance(i/fps),"T19 after");
        require(restored.Advance(1),"T19 restore");
        near(restored.Volume(),.46,1e-6,"T19 restored");
        near(f.Volume(),.46,1e-6,"T19 continuous");
    }
}
void sinks()
{
    std::array<int,3> order{0,1,2};
    do {
        for (double first : {2.,10.}) {
            std::vector<Transfer> jobs;
            for (int id:order) jobs.push_back({0,static_cast<std::size_t>(id),id==0?8.:6.});
            require(Allocate(jobs,{10},{first,10,10}),"T16-17");
            double left=10;
            for (auto j:jobs) {
                near(j.accepted,j.destination==0?std::min(first,4.):3.,1e-12,"split");
                left-=j.accepted;
            }
            near(left,first==2?2:0,1e-12,"remaining stock");
        }
    } while (std::next_permutation(order.begin(),order.end()));
    std::vector<Transfer> jobs{{0,0,4},{1,0,6}};
    require(Allocate(jobs,{4,6},{5}),"shared sink");
    near(jobs[0].accepted,2,1e-12,"sink limit");
    near(jobs[1].accepted,3,1e-12,"sink limit");
}
void terrain()
{
    Flow f(3,1,2);
    f.cells[1].water.h=.5;
    require(f.EditTerrain({{1,.2}},0),"E04.2 raise");
    near(f.Volume(),2,0,"E04.2 2 cubic metres on 4 square metres");
    near(f.cells[1].bed+f.cells[1].water.h,.7,1e-14,"E04.2 level");
    require(f.EditTerrain({{1,-.1}},0),"E04.2 lower");
    near(f.Volume(),2,0,"E04.2 lowering");
    f.cells[0].east=2;
    require(!f.EditTerrain({{0,.03},{1,.5,true}},.4),"wall and insufficient space");
    require(f.cells[0].bed==0 && !f.cells[1].solid && f.cells[1].bed==-.1 &&
            f.cells[1].water.h==.5 && f.cells[2].water.h==0,"atomic rejection");
    require(!f.EditTerrain({{1,1},{1,2}},.5) && !f.EditTerrain({{3,1}},1) &&
            !f.EditTerrain({{1,std::numeric_limits<double>::quiet_NaN()}},1),"invalid edits");
    require(f.EditTerrain({{1,.5,true}},.5),"displace around wall");
    require(f.cells[0].water.h==0 && f.cells[2].water.h==.5,"reachable cells only");
    f.sources={{0,1,.01,.01}};
    require(f.Advance(1) && f.cells[1].water.h==0,"blocked cell stays dry");
    near(f.cells[2].water.qx,0,1e-14,"solid pressure");
    near(f.Volume(),2.08,1e-12,"rain on exposed area only");
    f.sources={{1,2,1,1,1}};
    require(!f.Step(1.1),"source in blocked cell");
    require(f.EditTerrain({{1,0}},0) && f.Advance(1.1),"unblock");
    near(f.Volume(),2.18,1e-12,"unblocked budget");
}
void shores()
{
    Flow f(6,3,1);
    f.openEast=true;
    for (int cycle=0;cycle<10;++cycle) {
        const double now=f.time;
        f.sources={{now,now+1,.05,.05}};
        require(f.Advance(now+1) && f.Volume()>.6,"T06 fill");
        require(f.Advance(now+180) && f.Volume()<.01,"T06 drain");
        near(f.Volume()+f.lost,f.added,1e-8,"T06 balance");
    }
    for (int tilt:{0,1}) {
        Flow w(14,8,1);
        for (int y=0;y<8;++y) for (int x=0;x<14;++x) {
            auto& c=w.cells[y*14+x];
            if (x+y*tilt<10) c.water.h=1;
            if (x+y*tilt==9) {
                c.east=1.5;
                if (tilt) c.north=1.5;
            }
        }
        require(w.Advance(20),"T20");
        for (int y=0;y<8;++y) for (int x=0;x<14;++x)
            if (x+y*tilt>=10) near(w.cells[y*14+x].water.h,0,0,"T20 no leak");
    }
    Flow back(6,3,1);
    back.openEast=true;
    back.downstreamLevel=.5;
    require(back.Advance(4) && back.Volume()>0,"downstream backwater");
    near(back.Volume(),back.added-back.lost,1e-9,"backwater budget");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::string_view s(argv[1]);
    if (s=="Breach") breach();
    else if (s=="DryMomentum") dryMomentum();
    else if (s=="Rotated") rotated();
    else if (s=="Lakes") lakes();
    else if (s=="Sources") sources();
    else if (s=="Sinks") sinks();
    else if (s=="Shores") shores();
    else if (s=="Terrain") terrain();
    else return 2;
}
