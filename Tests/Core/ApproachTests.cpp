#include "Profiles.h"
#include "UniformValley.h"
#include <cstdlib>
#include <iostream>

namespace
{
using namespace Wave;
constexpr int Start=West-4;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << "FAIL " << why << '\n'; std::exit(1);}
}

void geometry()
{
    UniformValley reference;
    Lab::Valley scene(4);
    Flow b((Lab::Valley::Width-Start)*8,Height*8,.125);
    Flow bad(b.nx,b.ny,.25);
    require(!refineFrom(scene.field,bad,Start) && !refineFrom(scene.field,b,Start-1) &&
            !refineFrom(scene.field,b,West) && !refineFrom(scene.field,b,-1),"reject misaligned suffix");
    require(refineFrom(scene.field,b,Start) && b.section==32 && b.openEast,"dam four metres into fine grid");
    const auto& f=reference.field;
    for (int j=0;j<b.ny;++j) for (int i=0;i<b.nx;++i) {
        const auto& r=f.cells[j*f.nx+Start*8+i];
        const auto& c=b.cells[j*b.nx+i];
        require(c.bed==r.bed && c.water.h==r.water.h && c.east==r.east &&
                c.north==r.north && c.solid==r.solid,"identical reservoir, crest and channel");
    }
    for (double t:{0.,.099,.1,.101,.8,1.,2.,3.9,4.,72.}) {
        b.time=reference.field.time=t;
        fineBreach(scene.field,b);
        reference.updateBreach();
        for (int j=0;j<b.ny;++j)
            require(b.cells[j*b.nx+b.section-1].east==f.cells[j*f.nx+f.section-1].east,
                    "opening agrees with full map");
    }
    require(!refineFrom(scene.field,b,Start),"do not reset a running field");
}

void wetCut()
{
    Lab::Valley scene(4);
    const auto& f=scene.field;
    Flow a(Start*4,Rows,.25),b((Lab::Valley::Width-Start)*8,Height*8,.125);
    require(refineFrom(f,b,Start),"fine block");
    a.dry=f.dry;
    a.roughness=f.roughness;
    for (int j=0;j<a.ny;++j) for (int i=0;i<a.nx;++i)
        a.cells[j*a.nx+i]=f.cells[j*f.nx+i];
    const double initial=b.Volume();
    require(initial>0 && std::abs(a.Volume()+initial-scene.initial)<1e-7,"wet join budget");
    Profiles downstream(8,West,Start),wrong(8,West),invalid(8,West,West+1);
    require(downstream.offset==4 && !wrong.sample(b) && !invalid.sample(b) &&
            downstream.sample(b) && downstream.rates.size()==95,"measure from dam");
    std::ostringstream data;
    require(downstream.snapshot(b,0,0,data),"water upstream does not enter the dry reach");
    FluidJenda::InterfaceTransfer q;
    require(a.StepCoupled(b,.001,q) && std::abs(q.Net())<1.e-12 &&
            std::abs(b.Volume()-initial)<1.e-8 && b.crossed==0,"lake at rest with closed dam");
    // Deposit 1 m³ in the front-right wheel patch. The first four
    // rates through the dam section precede the 92 downstream profiles.
    const int x=(101-Start)*8;
    b.cells[186*b.nx+x].water.h=64;
    Bypass::Strip strip;
    require(strip.Capture(b,Start) && strip.Read(20,2340)[2]==16,"world position of wheels");
    std::fill(downstream.rates.begin(),downstream.rates.end(),0.);
    downstream.rates[0]=100;
    for (int m=West;m<=101;++m) downstream.rates[m-Start-1]=1;
    b.time=.1;
    require(downstream.accept(1.) && downstream.snapshot(b,1,1,data),"profiles exclude wet approach");
}
}

int main()
{
    geometry();
    wetCut();
}
