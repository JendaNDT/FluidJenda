#include "FluidJenda/Mixture.h"
#include "FluidJenda/Region.h"
#include "Valley.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;
void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double a,double b,double tol=1.e-10) {
    if (!(std::abs(a-b)<=tol)) {std::cerr<<a<<" != "<<b<<" tolerance "<<tol<<'\n';std::exit(1);}
}
PairProfile pair(bool oil=true)
{
    PairProfile p;
    check(SelectPair({{},oil?FluidMaterial::Oil():FluidMaterial::Honey()},p)==MixStatus::Ok,"profile");
    return p;
}
Mixture make(MixStart start=MixStart::Layered,int n=40)
{
    const bool oil=start!=MixStart::Uniform && start!=MixStart::Dissolving && start!=MixStart::Cosine;
    Mixture a;
    check(a.Start(pair(oil),n,start,oil?.5:.3,oil?.18:.1)==MixStatus::Ok,"init");
    return a;
}
void run(Mixture& a,int steps,double dt=.01,double stir=0)
{
    for (int i=0;i<steps;++i) check(a.Step(dt,{{},stir}),"step");
}
void pairs()
{
    auto p=pair();
    const auto oil=FluidMaterial::Oil(),honey=FluidMaterial::Honey();
    check(!FluidInteraction{{},oil}.CanTransfer() && !FluidInteraction{{},honey}.CanTransfer(),"direct");
    check(SelectPair({oil,honey},p)==MixStatus::UnsupportedPair && p.kind==PairKind::Oil,"unknown");
    check(SelectPair({honey,{}},p)==MixStatus::Ok && p.kind==PairKind::Solution,"symmetry");
    Mixture a=make();auto old=a.Save();
    p.temperatureC=30;
    check(a.Start(p,16,MixStart::Dissolving,.3,.1)==MixStatus::Invalid && a.Save()==old,"temperature");
}
void rest()
{
    auto a=make();run(a,20);
    const auto s=a.Totals();
    near(s.kg.water,.5);near(s.kg.other,.18);near(s.volume,.0007);near(s.oilBelow,0);
    near(a.PeakFluxSpeed(),0);near(a.MaxPressureResidual(),0);
    const auto w=a.Sample({.05,.05,0}),o=a.Sample({.05,.05,.055});
    check(w.layer==1 && o.layer==2,"ordering");
    near(w.pressurePa,9.81*(50+18));near(o.pressurePa,.015*900*9.81);
    check(a.Sample({.1,.05,.01}).medium==Medium::Outside,"outside");
    check(a.Sample({.01,.01,.071}).medium==Medium::Outside,"air");
}
void exchange()
{
    auto a=make(MixStart::Inverted);
    near(a.Totals().oilBelow,.0002);
    run(a,400);
    check(a.Totals().oilBelow<2.e-6 && a.PeakFluxSpeed()<.001,"separated");
    near(a.Totals().kg.other,.18);near(a.Totals().kg.water,.5);
    near(a.MaxPressureResidual(),0,1.e-12);
}
void walls()
{
    auto edge=pair();edge.angleDeg=65;
    Mixture a,b;check(a.Start(edge,40,MixStart::Stirred,.5,.18)==MixStatus::Ok,"wetting");
    b=make(MixStart::Stirred);
    run(a,4);run(b,4);
    double diff=0;
    for (std::size_t i=0;i<a.Cells().size();++i) diff+=std::abs(a.Cells()[i].other-b.Cells()[i].other);
    check(diff>1.e-8,"wall affinity");
    auto p=pair();p.tension=0;
    check(a.Start(p,40,MixStart::Stirred,.5,.18)==MixStatus::Ok,"zero tension");
    run(a,4);
    check(std::abs(a.Totals().overlap-b.Totals().overlap)>1.e-12,"interfacial force");
    near(a.Totals().kg.other,b.Totals().kg.other);
}
void shake()
{
    auto a=make();
    for (int i=0;i<60;++i) check(a.Step(.01,{{8,4,-12},0}),"shake");
    const auto mixed=a.Totals();
    run(a,200);
    check(mixed.oilBelow>1.e-5 && a.Totals().oilBelow<mixed.oilBelow,"return");
    near(a.Totals().kg.water,.5);
}
void buoyancy()
{
    auto a=make();
    const auto submerged=a.Buoyancy({.04,.04,.04},{.06,.06,.085});
    near(submerged.waterM3,4.e-6);near(submerged.oilM3,8.e-6);
    near(submerged.forceN,9.81*(.004+.0072),1.e-12);
    const auto spanning=a.Buoyancy({0,0,.045},{.1,.1,.055});
    near(spanning.forceN,9.81*(.05+.045));
}
void thin()
{
    Mixture a;
    check(a.Start(pair(),40,MixStart::Drop,.699,.0009)==MixStatus::ThinLayer,"thin status");
    near(a.Totals().kg.other,.0009);
    const auto drop=a.Droplets();
    check(drop.drops==1,"drop count");
    near(drop.largestDropDiameter,std::cbrt(6.e-6/3.141592653589793),1.e-10);
    LayerGrid g;check(a.Collapse(g)==MixStatus::ThinLayer,"no deletion");
}
void solution()
{
    double w=0,b=0;
    check(HoneyCharge(.3,.1,.18,w,b) && !HoneyCharge(.3,.1,1.01,w,b),"honey water");
    near(w,.318);near(b,.082);near(b/(w+b),.205);
    Mixture a;
    for (double c:{0.,.25,.82,1.}) {
        check(a.Start(pair(false),8,MixStart::Uniform,.4*(1-c),.4*c)==MixStatus::Ok,"pure");
        run(a,10);const auto s=a.Totals();near(s.mean,c);near(s.variance,0);
        MixProperties p;check(SolutionAt(c,20,p),"table");
        near(s.volume,.4/p.density);
        if (c==.82) {near(p.density,1420);near(p.viscosity,10);}
    }
    MixProperties p;
    check(!SolutionAt(-.1,20,p) && !SolutionAt(1.01,20,p) && !SolutionAt(.5,19,p),"bounds");
}
void diffusion()
{
    const int n=16;
    auto a=make(MixStart::Cosine,n);
    const double pi=3.141592653589793;
    const auto before=a.Totals().variance;
    run(a,1000);
    double error=0;
    for (int i=0;i<n;++i) {
        const double analytic=.25+.2*std::cos(pi*(i+.5)/n)*std::exp(-8.e-6*100*pi*pi*10);
        const auto c=a.Cells()[i];
        error=std::max(error,std::abs(analytic-c.other/(c.water+c.other)));
    }
    std::cout<<"max cosine error "<<error<<'\n';
    check(error<.00006 && a.Totals().variance<before,"cosine");
    near(a.Totals().mean,.25);
}
void dissolution()
{
    auto a=make(MixStart::Dissolving,12),b=a;
    near(a.Totals().kg.reserve,.1);near(a.Totals().kg.other,0);
    run(a,1000);run(b,1000,.01,.045);
    const auto q=a.Totals(),s=b.Totals();
    near(q.kg.reserve,.1*std::exp(-11));
    check(s.variance<.03*q.variance,"circulation at 10 s");
    run(b,200,.01,.045);check(b.Totals().variance<.001,"stirred at 12 s");
    near(s.kg.water,.3);near(s.kg.other+s.kg.reserve,.1);
    near(s.mean,.25,.00001);
    for (const auto& c:b.Cells()) check(c.other>=0 && c.water>=0 && c.other/(c.water+c.other)<=1,"bounded");
}
void layers()
{
    for (auto a:{make(),make(MixStart::Uniform,10)}) {
        LayerGrid g;Mixture b;
        check(a.Collapse(g)==MixStatus::Ok && b.Expand(g),"round trip");
        near(b.Totals().kg.other,a.Totals().kg.other);
        near(b.Totals().kg.water,a.Totals().kg.water);
        near(b.Totals().oilBelow,0);
        const auto old=b.Save();
        g.columns[0].momentum.x=.1;
        check(!b.Expand(g) && old==b.Save(),"momentum");
    }
    auto a=make(MixStart::Inverted);
    LayerGrid g;g.map=13;
    check(a.Collapse(g)==MixStatus::Unresolved && g.map==13,"order");
    run(a,2);
    check(a.Collapse(g)==MixStatus::Moving && g.map==13,"moving");
    a=make(MixStart::Dissolving,12);
    check(a.Collapse(g)==MixStatus::Unresolved,"reserve");
}
void resume()
{
    for (const auto start:{MixStart::Dissolving,MixStart::Stirred}) {
        Mixture::Bytes expected;
        for (int fps:{30,60,120}) {
            auto a=make(start,start==MixStart::Stirred?40:12);
            const double stir=start==MixStart::Dissolving?.025:0;
            for (int frame=0;frame<fps;++frame) {
                run(a,120/fps,1./120,stir);
                if (frame+1==fps/2 && fps!=30) {
                    const auto bytes=a.Save();
                    Mixture b;
                    check(b.Restore(bytes,6201) && bytes==b.Save(),"decode");
                    a=std::move(b);
                }
            }
            if (fps==30) expected=a.Save();
            else check(!expected.empty() && a.Save()==expected,"B4");
        }
    }
}
void corruption()
{
    auto a=make(MixStart::Dissolving,8);
    const auto bytes=a.Save();
    check(!bytes.empty() && !a.Restore(bytes,99),"map");
    auto bad=bytes;bad.pop_back();check(!a.Restore(bad,6201),"truncated");
    bad=bytes;bad[66]^=1;check(!a.Restore(bad,6201),"checksum");
    for (std::size_t k:{0,1,3,4,5,6,9,13,19}) {
        bad=bytes;std::fill_n(bad.begin()+k*8,8,255);
        std::uint64_t h=14695981039346656037ULL;
        for (std::size_t j=0;j<bad.size()-8;++j) h=(h^bad[j])*1099511628211ULL;
        for (int i=0;i<8;++i) bad[bad.size()-8+i]=std::uint8_t(h>>(8*i));
        check(!a.Restore(bad,6201),"forged block");
    }
    check(!a.Step(.1,{{},1.}) && !a.Step(NAN) && a.Save()==bytes,"B5");
    Region r;check(!r.Restore(bytes,6201),"v60 reader");
    Lab::Valley legacy;
    auto v=Lab::Valley::Decode(legacy.Encode());
    check(v && v->field.Material()==FluidMaterial::Water() && !Lab::Valley::Decode(bytes),"legacy");
}
void optics()
{
    auto oil=make();const auto w=oil.Sample({.05,.05,.02}),o=oil.Sample({.05,.05,.06});
    check(w.medium==Medium::Water && o.medium==Medium::Oil && o.fluid.optical.index>w.fluid.optical.index,"media");
    const auto sample=make(MixStart::Uniform,8).Sample({.05,.05,.01});
    check(sample.medium==Medium::Solution && sample.layer==3,"solution");
    near(sample.otherMassFraction,.25);near(sample.fluid.optical.index,1.372);
    const auto& optics=sample.fluid.optical;
    near(optics.Transmission(.1).z,std::pow(optics.Transmission(.05).z,2));
    check(optics.Transmission(.05).x>optics.Transmission(.05).z,"absorption");
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    const std::string_view s=argv[1];
    if (s=="Pairs") pairs();
    else if (s=="Rest") rest();
    else if (s=="Exchange") exchange();
    else if (s=="Walls") walls();
    else if (s=="Shake") shake();
    else if (s=="Buoyancy") buoyancy();
    else if (s=="Thin") thin();
    else if (s=="Solution") solution();
    else if (s=="Diffusion") diffusion();
    else if (s=="Dissolution") dissolution();
    else if (s=="Layers") layers();
    else if (s=="Resume") resume();
    else if (s=="Corrupt") corruption();
    else if (s=="Optics") optics();
    else return 1;
}
