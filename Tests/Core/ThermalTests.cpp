#include "Cases.h"
#include "FluidJenda/Region.h"
#include "FluidJenda/Mixture.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
using namespace ThermalLab;
using W=WaterHeat;
void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double x,double y,double tol=1.e-9)
{
    if (!(std::abs(x-y)<=tol)) {std::cerr<<x<<" vs "<<y<<'\n';std::exit(1);}
}
ThermalChamber make(int i)
{
    ThermalChamber a;
    check(a.Reset(setup(i))==HeatStatus::Ok,"setup");
    return a;
}
void balance(const HeatSample& a)
{
    near(a.errorKg,0,1.e-9);
    near(a.errorJ,0,a.ledger.throughputJ>0?.001*a.ledger.throughputJ:1.e-6);
    near(a.iceFraction+a.liquidFraction+a.vaporFraction,1);
    for (double f:{a.iceFraction,a.liquidFraction,a.vaporFraction}) check(f>=0 && f<=1,"fraction");
}
void cycles(int mode)
{
    auto a=make(mode);
    double last=0;
    int drips=0;
    std::uint64_t id=1;
    for (int i=0;i<1200;++i) {
        check(a.Step(.05,drive(mode,i,20)),"step");
        const auto s=a.Sample();
        balance(s);
        for (auto e:a.Events()) {
            check(e.tick==a.Tick() && e.id==id++ && e.seconds==s.time && e.kg>0,"event");
            if (e.kind==HeatEventKind::Drip) {
                ++drips;near(e.kg,.0001);
                check(e.impulseNs>0 && e.impulseNs<=e.kg,"impact");
            }
        }
        if ((i+1)%120==0) {
            check(s.ledger.condensedKg>last,"cycle");
            last=s.ledger.condensedKg;
        }
    }
    const auto s=a.Sample();
    near(s.ledger.returnedKg,drips*.0001);
    near(s.ledger.evaporatedKg,s.vaporKg+s.ledger.condensedKg+s.ledger.exhaustKg);
    check(drips>0 && s.ledger.lidJ>0 && s.ledger.boiledKg==0 && s.ledger.condensedKg>s.filmKg,"lid");
    if (mode==Closed) near(s.ledger.exhaustKg,0);
    else check(s.ledger.exhaustKg>0 && s.ledger.exhaustJ>0,"outflow");
}
void table()
{
    WaterProperties x;
    check(W::Liquid(293.15,x),"20 C");near(x.density,998.21);near(x.viscosity,.001002);
    check(W::Liquid(353.15,x),"80 C");near(x.viscosity,.000354);near(x.conductivity,.670);
    check(!W::Liquid(253.15,x) && !W::Liquid(NAN,x),"range");
    near(W::SaturationKgM3(293.15),.01729,.0001);
    auto a=make(Equal);
    auto c=setup(Equal);c.pressurePa=95000;
    check(a.Reset(c)==HeatStatus::Unsupported,"pressure");
    check(a.Reset({},FluidMaterial::Oil())==HeatStatus::Unsupported,"oil");
}
void equal()
{
    auto a=make(Equal);
    check(a.Advance(1200,.05),"contact");
    auto s=a.Sample();
    near(s.waterK,293.15,.1);near(s.bodyK,293.15,.1);balance(s);
    near(s.ledger.bodyToPoolJ,(s.waterK-283.15)*418);
    auto b=make(Closed);check(b.Advance(1200,.05),"isolated");
    near(b.Sample().errorJ,0,1.e-6);
    HeatInput u;u.dissipationW=50;u.ambientW=-10;
    check(b.Step(.05,u),"heat terms");
    near(b.Sample().ledger.dissipationJ,2.5);
    balance(b.Sample());
}
void winter()
{
    auto a=make(Winter);
    const auto start=a.Sample();
    check(a.Advance(600,.05,drive(Winter,0,20)),"cold");
    auto s=a.Sample();balance(s);
    near(s.waterK,268.15);near(s.iceKg,.1);
    check(s.surface.iceDepthM>start.surface.levelM,"expansion");
    near(s.surface.freeAreaM2,0);near(s.surface.OpenFlux(.05),0);
    near(s.surface.SurfaceZ(.01),s.surface.levelM);
    check(a.Advance(600,.05,drive(Winter,600,20)),"warm");
    s=a.Sample();balance(s);
    near(s.waterK,278.15);near(s.liquidKg,.1);near(s.surface.OpenFlux(.02),.02);
    near(s.surface.SurfaceZ(.001),start.surface.levelM+.001);
}
void melt()
{
    auto a=make(Melt);
    const auto u=drive(Melt,0,20);
    check(a.Advance(600,.05,u),"half");
    const auto s=a.Sample();
    near(s.iceFraction,.5,1.e-8);near(s.waterK,W::MeltK);
    near(s.surface.displacedM3,.05/999.84);
    ThermalChamber b;
    check(b.Restore(a.Save(),6301) && b.Events().empty(),"restore");
    check(a.Advance(600,.05,u) && b.Advance(600,.05,u) && b.Save()==a.Save(),"continuation");
    near(b.Sample().iceKg,0);balance(b.Sample());
}
void transfer()
{
    auto a=make(Equal),b=make(Closed);
    const double sum=a.Sample().energyJ+b.Sample().energyJ;
    check(b.TransferTo(a,.05),"transfer");
    near(a.Sample().waterK,273.15+40./1.5);
    near(a.Sample().energyJ+b.Sample().energyJ,sum);
    balance(a.Sample());balance(b.Sample());
    auto cold=make(Melt);
    auto old=a.Save();
    check(!cold.TransferTo(a,.02) && !a.TransferTo(a,.01) && old==a.Save(),"reject");
}
void boiling()
{
    auto a=make(Boil);
    check(a.Advance(1200,.05,drive(Boil,0,20)),"boiling");
    const auto s=a.Sample();balance(s);
    near(s.waterK,373.15);near(s.ledger.boiledKg,1500/W::Vaporization);
    near(s.ledger.evaporatedKg,0);
    auto old=a.Save();
    HeatInput u;u.heaterW=1.e9;
    check(!a.Step(.05,u) && old==a.Save(),"not enough mass");
}
void humidity()
{
    auto a=make(Closed);
    HeatInput u;u.evaporationM3s=.001;
    check(a.Step(.05,u),"evaporation");
    const double first=a.Sample().vaporKg;
    check(a.Step(.05,u) && a.Sample().vaporKg<2*first,"humidity feedback");
    check(a.Advance(1000,.05,u),"saturation");
    near(a.Sample().humidity,1,1.e-6);near(a.Sample().filmKg,0);
    balance(a.Sample());
}
void mist()
{
    auto a=make(Closed);
    auto u=drive(Closed,0,20);
    u.mistFraction=.25;
    check(a.Step(.05,u) && a.Sample().vaporKg>0,"dry gas");
    near(a.Sample().mistExtinctionPerM,0);
    check(a.Advance(59,.05,u),"suspended condensate");
    const auto s=a.Sample();
    check(s.mistKg>0 && s.mistExtinctionPerM>0,"fog");
    near(s.mistKg+s.filmKg+s.ledger.returnedKg,s.ledger.condensedKg);
    balance(s);
    ThermalChamber b;
    check(b.Restore(a.Save(),6301) && b.Advance(40,.05),"capture");
    const auto r=b.Sample();
    near(r.mistKg,s.mistKg*std::exp(-1.),1.e-12);
    near(r.ledger.lidJ,s.ledger.lidJ);
    balance(r);
}
void legacy()
{
    Region r;
    r.grid=std::make_unique<Flow>(10,10,.01);
    for (auto& c:r.grid->cells) c.water.h=.03;
    Region copy;
    check(copy.Restore(r.Save(),r.map),"legacy save");
    ThermalChamber a;
    check(a.ImportPool(copy)==HeatStatus::Ok,"pool");
    near(a.Sample().waterK,293.15);near(a.Sample().liquidKg,.3);
    check(copy.Save()==r.Save(),"nondestructive");
}
void drying()
{
    PairProfile p;
    check(SelectPair({{},FluidMaterial::Honey()},p)==MixStatus::Ok,"profile");
    Mixture m;
    check(m.Start(p,8,MixStart::Uniform,.3,.1)==MixStatus::Ok,"mixture");
    ThermalChamber a;
    check(a.ImportMixture(m)==HeatStatus::Unsupported,"not pure");
    DryingReceipt r;
    check(DrySolution(m,.001,r)==HeatStatus::Ok,"dry");
    near(r.soluteKg,0);near(r.waterKg,.001);near(m.Totals().kg.water,.299);
    near(m.Totals().kg.other,.1);near(r.externalJ+.001*20*4180,r.vaporJ);
    Mixture b;check(b.Restore(m.Save(),6201),"resume drying");
    auto old=b.Save();
    check(DrySolution(b,.1,r)==HeatStatus::Invalid && b.Save()==old,"overdraw");
    near(r.waterKg,.001);
    check(m.Start(p,8,MixStart::Uniform,.3,0)==MixStatus::Ok && a.ImportMixture(m)==HeatStatus::Ok,"pure");
    check(SelectPair({{},FluidMaterial::Oil()},p)==MixStatus::Ok &&
          m.Start(p,40,MixStart::Layered,.5,.18)==MixStatus::Ok &&
          DrySolution(m,.001,r)==HeatStatus::Unsupported,"oil");
}
void replay()
{
    ThermalChamber::Bytes expected;
    std::vector<HeatEvent> reference;
    for (int fps:{30,60,120}) {
        auto a=make(Closed);
        std::vector<HeatEvent> history;
        for (int frame=0;frame<6*fps;++frame) {
            if (frame==fps*3 && fps!=30) {
                ThermalChamber b;
                check(b.Restore(a.Save(),6301),"vapor restore");
                a=std::move(b);
            }
            check(a.Advance(120/fps,1./120,drive(Closed,frame,fps)),"accelerated");
            history.insert(history.end(),a.Events().begin(),a.Events().end());
            if (a.PresentDue(fps==30)) balance(a.Sample());
        }
        if (fps==30) {expected=a.Save();reference=history;}
        check(a.Save()==expected && history.size()==reference.size(),"B4");
        for (std::size_t i=0;i<history.size();++i)
            check(history[i].id==reference[i].id && history[i].kind==reference[i].kind &&
                  history[i].tick==reference[i].tick && history[i].kg==reference[i].kg,"timeline");
    }
}
void errors()
{
    auto a=make(Closed);
    const auto u=drive(Closed,0,20);
    check(a.Step(.05,u),"baseline");
    auto b=a.Save(),bad=b;
    bad[94]^=1;
    check(!a.Restore(b,23) && !a.Restore(bad,6301),"header");
    bad.pop_back();
    HeatInput invalid;invalid.ambientW=NAN;
    check(!a.Restore(bad,6301) && !a.Step(.5,u) && !a.Step(.1,invalid) && !a.Step(-.1) &&
          !a.Advance(0,.01) && a.Save()==b && !a.Events().empty(),"atomic");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view test=argv[1];
    if (test=="Table") table();
    else if (test=="Equal") equal();
    else if (test=="Winter") winter();
    else if (test=="Melt") melt();
    else if (test=="Transfer") transfer();
    else if (test=="Boil") boiling();
    else if (test=="Humidity") humidity();
    else if (test=="Closed") cycles(Closed);
    else if (test=="Open") cycles(Open);
    else if (test=="Mist") mist();
    else if (test=="Legacy") legacy();
    else if (test=="Drying") drying();
    else if (test=="Replay") replay();
    else if (test=="Errors") errors();
    else return 1;
}
