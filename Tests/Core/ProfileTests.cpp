#include "Profiles.h"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
using namespace Wave;
void require(bool ok,const char* message)
{
    if (!ok) {std::cerr << "FAIL " << message << '\n'; std::exit(1);}
}
bool near(double x,double expected) {return std::abs(x-expected)<1e-12;}

void discharges()
{
    Flow f(7,3,.25);
    std::vector<double> q;
    require(!f.Discharges(0,q) && !f.Discharges(7,q),"invalid stride");
    for (auto& cell:f.cells) cell.water={1,-2,0};
    f.cells[1].east=2;
    f.cells[7+2].solid=true;
    f.cells[7+2].water={};
    require(f.Discharges(2,q) && q.size()==3,"all internal cuts including last");
    require(near(q[0],-.5) && near(q[1],-1.5) && near(q[2],-1.5),"reverse flow with barriers");
    require(f.time==0 && f.steps==0 && f.crossed==0 && f.cells[0].water.qx==-2,"passive");
    f.section=2;
    require(f.Step(.003) && near(f.crossed,q[0]*f.lastDt),"solver discharge");
    f.cells[1].water.h=std::numeric_limits<double>::quiet_NaN();
    require(!f.Discharges(2,q),"invalid water");
    f.cells.clear();
    require(!f.Discharges(2,q),"truncated cells");
}

void retry()
{
    Flow f(2,1,1);
    f.cells[0].water.h=.075;
    f.westFlux={{-1,0,0,true}};
    f.section=1;
    std::vector<double> q;
    require(f.Discharges(1,q) && q[0]>0 && f.Step(.1) && f.retries>0,"retry");
    require(near(f.crossed,q[0]*f.lastDt) && near(f.crossed,f.cells[1].water.h),"accepted dt only");
}

void geometry(int res)
{
    Flow f(Width*res,Height*res,1./res);
    Profiles p(res);
    require(channel(f,res) && p.sample(f) && p.rates.size()==Width-1,"one metre spacing");
    require(p.axis[101-West]-14==93,"bypass patch");
    // Deposit 1 m³ in the 25 cm patch at x=101. A varying 2x2 field
    // must produce the same mean, cross section and volume as a single cell.
    const int n=res/4;
    for (int j=0;j<n;++j) for (int i=0;i<n;++i)
        f.cells[(93*n+j)*f.nx+(101-West)*res+i].water.h=16+(2*i+1-n)+(2*j+1-n);
    std::ostringstream data;
    require(!p.snapshot(f,0,1,data),"unbalanced reach");
    for (int m=0;m<101-West;++m) p.rates[m]=2;
    require(!p.accept(-.5) && p.accept(.5) && !p.accept(.5),"integrate sample exactly once");
    std::ostringstream out;
    require(p.snapshot(f,0,1,out),"balanced reaches");
    std::istringstream input(out.str());
    for (int m=0;m<Width;++m) {
        int tick,x;
        double y,in,exit,v,a,lower,centre,upper;
        require(row(input,tick,x,y,in,exit,v,a,lower,centre,upper) && x==m+West,"profile sequence");
        if (x==101) require(y==26.875 && v==1 && a==4 && in==1 && exit==0 &&
                           lower==16 && centre==0 && upper==0,"fixed area and volume");
        else require(v==0 && a==0 && lower==0,"other reaches");
    }
}
}
int main()
{
    discharges();
    retry();
    geometry(4);
    geometry(8);
}
