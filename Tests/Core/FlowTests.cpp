#include "FluidJenda/Flow.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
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
        std::cout << n << (b ? " B " : " A ") << "MAE_mm " << mean << " max_mm " << maxError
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
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::string_view s(argv[1]);
    if (s=="Breach") breach();
    else if (s=="Rotated") rotated();
    else return 2;
}
