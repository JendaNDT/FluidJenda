#include "Profiles.h"
#include "ReturnFlow.h"
#include <cstdlib>
#include <iostream>

namespace
{
using namespace Wave;
void require(bool ok,const char* message)
{
    if (!ok) {std::cerr << "FAIL " << message << '\n'; std::exit(1);}
}
bool near(double x,double expected) {return std::abs(x-expected)<1e-12;}

void bounds()
{
    for (int origin:{West,Shifted}) {
        Interval a;
        std::istringstream s("1,0.5,0.5,2,0.25,0"),faces("1,98,-1,2,3\n1,161,3,4,-2");
        require(a.read(s,faces,1,0,origin)==(origin==Shifted),"only shifted section can be wider");
    }
    for (auto line:{"1,256,1,1,1","1,-1,1,1,1"}) {
        Interval a;
        std::istringstream s("1,0.5,0.5,1,0.125,0"),faces(line);
        require(!a.read(s,faces,1,0,Shifted),"out of range lane");
    }
}

void geometry()
{
    for (int res:{4,8}) {
        Flow a(Width*res,Height*res,1./res),b((Width-4)*res,Height*res,1./res);
        require(channel(a,res) && !channel(b,res) && channel(b,res,Shifted),"shift domain");
        Profiles old(res),moved(res,Shifted);
        require(moved.width==88 && moved.sample(b) && !old.sample(b),"profile interval");
        for (int m=0;m<moved.width;++m)
            require(old.axis[m+4]==moved.axis[m],"identical y position");
        for (int j=0;j<b.ny;++j) for (int i=0;i<b.nx;++i)
            require(b.cells[j*b.nx+i].bed==a.cells[j*a.nx+i+4*res].bed,"identical bed");
        Bypass::Strip strip;
        require(strip.Capture(b,Shifted) && !strip.Capture(b,West),"world position of wheels");
    }
}

void returns()
{
    Flow f(1,2*Rows,.125);
    Interval a;
    a.dt=.125;
    a.rates[100]={-.25,1,-1,true};
    a.rates[101]={1,2,3,true};
    a.net=.75*.25*a.dt;
    a.impose(f);
    std::ostringstream log;
    f.cells[201].water.h=2;
    require(routeReturns(f,a,log),"wet sibling accepts reverse demand");
    require(near(f.westFlux[200].volume,0) && near(f.westFlux[201].volume,-.5),"local split");
    require(near(a.rates[100].volume,-.25) && near(a.rates[101].volume,1),"unchanged lanes");
    require(f.westFlux[200].normal==1 && f.westFlux[200].tangent==-1,"unchanged impulse");
    f.lastDt=a.dt;
    Audit audit;
    audit.accept(f);
    require(audit.check(a) && near(audit.reverse,.25*.25*a.dt),"reverse budget");
    f.cells[201].water.h=0;
    a.impose(f);
    require(routeReturns(f,a,log) && near(a.rates[100].volume,0) &&
            near(a.rates[101].volume,.75),"dry pair draws from active neighbour");
    require(near(f.westFlux[199].volume,0) && !f.westFlux[199].active,"preserve walls");
    a.rates[100].volume=-1;
    a.rates[101]={};
    a.impose(f);
    require(!routeReturns(f,a,log),"reject unmet demand");
}
}
int main()
{
    bounds();
    geometry();
    returns();
}
