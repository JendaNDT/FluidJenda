#include "Fixture.h"
#include "FluidJenda/Whitewater.h"
#include <algorithm>
#include <string_view>

namespace {
using namespace SpillTest;
void near(double a,double b,double tol=1.e-10) {check(std::abs(a-b)<=tol,"tolerance");}
void fill(Flow& g,double u=0)
{
    for (auto& c:g.cells) c.water={.5,.5*u,0};
}
void advance(Flow& g,Aeration& a,double dt,int n)
{
    for (int i=0;i<n;++i) {
        g.time+=dt;
        check(a.Advance(g,dt),"advance");
    }
}
void quiet()
{
    Flow g(10,4,.03);fill(g);
    Aeration a;check(a.Reset(g),"reset");
    for (int j=0;j<60;++j) {
        advance(g,a,1./60,60);
        for (const auto& c:a.Appearance(g)) near(c.brightening+c.haze,0,0);
    }
    near(a.Time(),60);near(a.Area(),0,0);
    check(a.Bubbles().empty() && !a.Balance().generated,"no spontaneous foam");
}
void transport()
{
    Flow g(160,1,.02);fill(g,.2);Aeration a;
    check(a.Reset(g) && a.Seed(g,20,.0002),"seed");
    advance(g,a,.01,500);
    double moment=0;
    for (int i=0;i<g.nx;++i) moment+=(i-20)*g.dx*a.Patches()[i].area;
    near(moment/a.Area(),1.,1.e-8);
}
void decay()
{
    Flow g(4,4,.1,FluidMaterial::Oil());fill(g);
    Aeration a;FoamSettings cfg;cfg.halfLife=2;
    check(a.Reset(g,cfg) && a.Seed(g,1,.02),"seed");
    near(a.Balance().saturated,.01);
    advance(g,a,.01,400);near(a.Area()/.01,.25);
    near(a.Balance().decayed,.0075);
    g.cells[1].water={};advance(g,a,.01,1);
    near(a.Balance().dried,.0025);near(a.Area(),0);
}
void bubble()
{
    Flow g(2,2,.1);fill(g);Aeration a;
    check(a.Reset(g) && a.AddAir(g,{{.05,.05,.3},.001,.1,1.e-6}),"air");
    check(a.Appearance(g)[0].haze>0,"haze");
    advance(g,a,.01,299);
    check(a.Bubbles().size()==1 && !a.Area(),"below");
    advance(g,a,.01,1);near(a.Time(),3);
    check(a.Bubbles().empty() && a.Area()>0,"surface");
    near(a.Balance().vented,1.e-6);near(a.Appearance(g)[0].haze,0);
}
void barrier()
{
    Flow g(4,2,.1);fill(g,.5);Aeration a;
    g.cells[1].east=.6;g.cells[5].water={};
    check(a.Reset(g) && a.Seed(g,0,.005) && a.Seed(g,4,.005) &&
          a.AddAir(g,{{.05,.05,.4},.001,.1,1.e-6}),"start");
    advance(g,a,.05,30);
    near(a.Patches()[2].area+a.Patches()[5].area+a.Patches()[6].area,0,0);
    check(a.Bubbles()[0].position.x<.2,"air wall");
    const double area=a.Area();
    g.time+=1;
    check(!a.Advance(g,1),"CFL");near(a.Area(),area,0);
}
void trigger()
{
    Flow g(2,2,.1);fill(g);Aeration a;check(a.Reset(g),"init");
    FoamInput s{1,{.1,.1,.5},.001,0,0,0};
    g.time=.01;check(a.Advance(g,.01,{s}) && !a.Area(),"below start");
    s.relativeSpeed=2;
    g.time=.02;check(a.Advance(g,.01,{s}) && a.Area()>0,"start");
    s.relativeSpeed=0;
    g.time=.03;check(a.Advance(g,.01,{s}) && a.Patches()[3].active,"continue");
    near(a.Patches()[3].duration,.02);
    advance(g,a,.01,1);check(!a.Patches()[3].active,"stop");
    s.energy=0;s.shear=1500;
    g.time=.05;check(a.Advance(g,.01,{s}) && a.Patches()[3].active,"shear");
    s.shear=0;s.relativeSpeed=2;s.overflow=.002;
    g.time=.06;check(a.Advance(g,.01,{s}) && a.Patches()[3].active,"weir");
}
void detail()
{
    Rig s;
    for(int i=0;i<500;++i) s.step();
    const double area=s.pool.foam->Area();
    check(area>0,"impact");
    const auto n=s.pool.foam->Bubbles().size();
    for (int i=0;i<100;++i) {
        check(s.pool.ResizeGrid(i%2==0),"remap");
        near(s.pool.foam->Area(),area);
        check(s.pool.foam->Bubbles().size()==n,"same air");
    }
}
void rollback()
{
    Rig s;
    const auto top=s.top.Save(),pool=s.pool.Save();
    check(!top.empty() && !pool.empty(),"save");
    check(!s.pool.StepSpillway(s.top,s.sites(),.2),"bad step");
    check(!s.pool.StepSpillway(s.top,{{.159,.15,.57},{.159,.15,.57}},1./1200),"overlap");
    check(top==s.top.Save() && pool==s.pool.Save(),"transaction");
    for (int i=0;i<900;++i) s.step();
    const auto current=s.pool.Save();auto bytes=current;
    bytes[bytes.size()-8]^=1;
    check(!s.pool.Restore(bytes,6101) && s.pool.Save()==current,"invalid file");
}
void replay()
{
    Rig s;
    for (int i=0;i<960;++i) s.step();
    const auto pool=s.pool.Save(),top=s.top.Save();
    check(!s.pool.particleIds.empty() && s.pool.foam->Area()>0 && !s.pool.foam->Bubbles().empty(),"mixed");
    Rig b;
    const auto empty=b.pool.Save(),donor=b.top.Save();
    check(!b.pool.RestoreSpillway(b.top,pool,donor,6101) &&
          b.pool.Save()==empty && b.top.Save()==donor,"mixed clocks");
    check(b.pool.RestoreSpillway(b.top,pool,top,6101) && b.pool.Save()==pool,"round trip");
    for (int i=0;i<3000;++i) {s.step();b.step();}
    check(s.pool.Save()==b.pool.Save() && s.top.Save()==b.top.Save(),"resume");
    check(s.pool.drops->Particles().empty() && s.pool.foam->Bubbles().empty(),"landed");
    near(s.top.Volume(),.00063);near(s.pool.Volume(),.08109);
}
void presentation()
{
    Region::Bytes reference;
    for (int fps:{30,60,120}) {
        Rig s;Whitewater view;bool seen=false;
        for (int i=1;i<=2400;++i) {
            s.step();
            if (fps==30) continue;
            view.Observe(s.pool);view.Observe(s.pool);
            if (i%(s.hz/fps)) continue;
            auto f=view.Read(s.pool,256),limit=view.Read(s.pool,3);
            check(limit.air.size()+limit.spray.size()<=3,"budget");
            if (f.air.size()>3) check(limit.air.size()==3 && limit.spray.empty(),"priority");
            seen|=!f.spray.empty();
        }
        if (fps==30) reference=s.pool.Save();
        else check(seen && s.pool.Save()==reference && !reference.empty(),"T14");
    }
}
void resolution()
{
    for (int f:{1,2}) {
        Rig s(f);
        for (int i=0;i<2400;++i) {
            s.step();
            if (i==1200) {
                const auto k=MeasureStream(*s.pool.drops);
                check(k.components>1 && k.largest>1,"breakup");
            }
        }
        near(s.pool.Volume(),.08109);
        check(s.pool.particleIds.empty() && s.pool.foam->Area()>0,"returned");
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view name=argv[1];
    if (name=="Quiet") quiet();
    else if (name=="Transport") transport();
    else if (name=="Decay") decay();
    else if (name=="Bubble") bubble();
    else if (name=="Barrier") barrier();
    else if (name=="Trigger") trigger();
    else if (name=="Detail") detail();
    else if (name=="Rollback") rollback();
    else if (name=="Replay") replay();
    else if (name=="Presentation") presentation();
    else if (name=="Resolution") resolution();
    else return 1;
}
