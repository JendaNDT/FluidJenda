#include "Bypass.h"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
using namespace Bypass;
void require(bool ok,const char* message)
{
    if (!ok) {std::cerr << "FAIL " << message << '\n'; std::exit(1);}
}

bool near(double x,double expected) {return std::abs(x-expected)<1e-12;}

// Front right at x=101.2, y=23.38 m. Reproduce the bed contribution
// to the matched depth comparison separately from any water solve.
void bank()
{
    const double coarse=Lab::RiverBed(101.125,23.375);
    const double fine=Lab::RiverBed(101.1875,23.4375);
    double mean=0;
    for (double x:{101.0625,101.1875}) for (double y:{23.3125,23.4375})
        mean+=.25*Lab::RiverBed(x,y);
    require(near(mean-coarse,.001364517436556),"bed change on common area");
    require(near(fine-mean,-.006992628656546),"local bed relative to mean");
}

void inheritedBed()
{
    Lab::Valley fine(8),original(8),coarse(4);
    auto& f=fine.field;
    require(!InheritBed(coarse),"wrong grid");
    auto& last=f.cells.back();
    last.water.h=.1;
    require(!InheritBed(fine) && f.cells[f.section].bed==original.field.cells[f.section].bed,
            "refuse wet reach before changing any cell");
    last.water.h=0;
    require(InheritBed(fine),"dry fine grid");
    for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i) {
        const auto& c=f.cells[j*f.nx+i];
        const auto& ref=original.field.cells[j*f.nx+i];
        const auto& parent=coarse.field.cells[(j/2)*coarse.field.nx+i/2];
        require(c.bed==(i<f.section?ref.bed:parent.bed),"only copy downstream elevations");
        require(c.water.h==ref.water.h && c.water.qx==ref.water.qx && c.water.qy==ref.water.qy &&
                c.east==ref.east && c.north==ref.north && c.solid==ref.solid,"water and faces intact");
    }
    require(f.Volume()==original.initial && f.roughness==original.field.roughness,
            "initial volume and roughness");
    fine.Breach();
    require(!InheritBed(fine),"never replace bed after breach");
}

void plane(int res)
{
    FluidJenda::Flow f(128*res,64*res,1./res);
    Strip a,b;
    Sample sample;
    const auto h=[](double x,double y,double time){return .1+.01*x+.003*y+.02*time;};
    for (auto* strip:{&a,&b}) {
        for (int j=0;j<f.ny;++j) for (int i=0;i<2*res;++i)
            f.cells[j*f.nx+101*res+i].water.h=Deck+h((i+.5)/res,(j+.5)/res,f.time);
        require(strip->Capture(f),"capture");
        f.time+=1;
    }
    for (int step:{0,1,25,1418,Duration}) {
        require(Measure(a,b,.75,step,sample),"valid interval");
        for (int k=0;k<4;++k) {
            const double x=k%2?.2:1.8,y=(k<2?9.2:6.8)+step*.01;
            require(near(sample[k][1],h(x,y,.75)),"interpolated wheel on a plane");
            const auto centre=[](double z,int r){return (std::floor(z*r+1e-9)+.5)/r;};
            require(near(sample[k][0],h(centre(x,res),centre(y,res),.75)),"cell under wheel");
            require(near(sample[k][2],h(centre(x,4),centre(y,4),.75)),"common cell mean");
        }
    }
    require(!Measure(a,b,1.1,0,sample) && !Measure(a,b,.2,Duration+1,sample) &&
            !Measure(b,a,.2,0,sample),"no extrapolation");
    auto& cell=f.cells[101*res];
    cell.water.h=std::numeric_limits<double>::quiet_NaN();
    require(!a.Capture(f),"NaN");
    cell.water.h=0;
    cell.solid=true;
    require(!a.Capture(f),"solid");
}
}

int main()
{
    bank();
    inheritedBed();
    plane(4);
    plane(8);
    Strip a,b;
    a.res=b.res=8;
    a.depths.assign(16*512,Deck-.1);
    b.depths.assign(16*512,Deck+.1);
    b.time=1;
    Sample s;
    require(Measure(a,b,.25,0,s) && s[0][0]==0,"subtract deck after time interpolation");
    // FR at exactly y=9.25, x=101.2. One wet fine cell over a dry deck.
    a.depths[74*16+1]=Deck+.4;
    require(Measure(a,a,0,5,s),"initial frame");
    require(near(s[1][0],.4) && near(s[1][2],.025) && near(s[1][1],.125),
            "positive side of boundary, mean and bilinear before clipping");
    require(s[0][0]==0 && s[2][0]==0 && s[3][0]==0,"other wheels dry");
    require(Measure(a,a,0,4,s) && s[1][0]==0,"before boundary");
    require(Measure(a,a,0,Duration,s) && s[1][0]==0,"continue after threshold");
    return 0;
}
