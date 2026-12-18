#include "Cases.h"
#include <string_view>
#include <limits>

namespace {
using namespace SoundLab;
SoundFrame frame(int tick=1)
{
    SoundFrame f;
    f.world=8;f.tick=tick;f.dt=1./120;f.time=tick*f.dt;
    return f;
}
SoundInput source(SoundKind kind=SoundKind::Drop)
{
    SoundInput s;
    s.id=1;s.kind=kind;s.impulseNs=.001;s.flowM3s=.02;s.slope=.2;
    return s;
}
void isolated()
{
    Rig r(Rain);
    WaterSound mix;
    for (int i=0;i<60;++i) check(mix.Submit(r.next()) && mix.Voices().empty(),"silence");
    auto f=r.next();
    check(f.inputs.size()==1,"impact");
    f.inputs.push_back(f.inputs.front());
    check(mix.Submit(f) && mix.Report().started==1 && mix.Report().duplicates==1,"unique");
    std::vector<std::int16_t> pcm;
    check(mix.Render(pcm) && !mix.Render(pcm) && !mix.Submit(f),"single consumption");
    check(!r.area.StepDrops(-1) && !mix.Submit(f),"rejected");
    auto g=r.next();g.inputs=f.inputs;
    check(mix.Submit(g) && !mix.Report().started,"stale contact");
    for (int i=0;i<30;++i) check(mix.Submit(r.next()),"tail");
    check(mix.Voices().empty(),"end");
}
void budget()
{
    Rig r(Rain);
    WaterSound mix;
    unsigned merged=0,started=0,skipped=0,peak=0;
    for (int i=0;i<960;++i) {
        auto f=r.next();
        check(mix.Submit(f),"rain");
        peak=std::max(peak,unsigned(mix.Voices().size()));
        merged+=mix.Report().merged;started+=mix.Report().started;skipped+=mix.Report().skipped;
    }
    check(peak<=32 && merged>1000 && started+merged+skipped==3001 && mix.Voices().empty(),"budget");
    auto f=frame();
    for (int i=0;i<64;++i) {
        auto a=source();a.id=i+1;a.position.x=i;
        f.inputs.push_back(a);
    }
    check(mix.Submit(f) && mix.Report().skipped==32 && mix.Voices().front().source.id==1,"nearest");
    WaterSound b;
    std::reverse(f.inputs.begin(),f.inputs.end());check(b.Submit(f),"reversed");
    std::vector<std::int16_t> x,y;
    check(b.Render(x) && mix.Render(y) && x==y,"canonical");
}
void listener()
{
    Rig r(Dive);
    WaterSound mix;
    bool last=false;
    int changes=0;
    double wet=0,air=0;
    for (int j=0;j<960;++j) {
        check(mix.Submit(r.next()),"dive");
        if (mix.Report().submerged!=last) {++changes;last=!last;}
        if (j==300) wet=mix.Voices().front().cutoffHz;
        if (j==750) air=mix.Voices().front().cutoffHz;
    }
    check(changes==2 && !last && wet<air*.2,"hysteresis");
    const auto v=r.area.View();
    check(!Listen(v,{.3,.5,.1},1,8,.01).validWater,"layer");
    check(!Listen(v,{.3,.5,.1},0,10,.01).validWater,"stale");
    check(!Listen(v,{.3,.5,-.05},0,v.grid->time,.01).validWater,"bed");
    r.area.grid->cells[0].solid=true;
    check(!Listen(v,{.01,.01,.1},0,v.grid->time,.01).validWater,"solid");
    Flow oil(2,2,.1,FluidMaterial::Oil());
    oil.cells[0].water.h=.15;
    WaterView test;test.grid=&oil;
    const auto l=Listen(test,{.05,.05,.05},0,0,0);
    check(l.validWater && l.material==2 && std::abs(l.immersionM-.1)<1.e-10,"liquid");
}
void shield()
{
    auto f=frame();
    auto a=source(),b=a,c=a;
    b.id=2;b.position.x=.3;b.occlusion=1;c.layer=1;
    f.inputs={a,b,c};
    WaterSound mix;
    check(mix.Submit(f) && mix.Voices().size()==2,"layers");
    const auto& v=mix.Voices();
    check(v[0].gain>4*v[1].gain && v[0].cutoffHz>4*v[1].cutoffHz,"wall");
}
void restore()
{
    auto f=frame();
    f.inputs={source(),source(SoundKind::Brook)};
    WaterSound mix;
    check(mix.Submit(f) && mix.Voices().size()==2,"before");
    check(!mix.Submit(f) && mix.Voices().size()==2,"pause");
    check(mix.Submit(f,true) && mix.Voices().size()==1 && mix.Voices()[0].source.kind==SoundKind::Brook,"load");
    f.world++;f.inputs.clear();
    check(mix.Submit(f) && mix.Voices().empty(),"new world");
    mix.Clear();check(mix.Voices().empty(),"clear");
}
void curve()
{
    WaterSound mix;
    auto f=frame();
    auto a=source(SoundKind::Brook);a.slope=0;
    const auto level=[&](int tick,double value){
        f=frame(tick);a.flowM3s=.03*std::pow(value/.25,2);f.inputs={a};
        check(mix.Submit(f),"level");
    };
    level(1,.018);check(mix.Voices().empty(),"below");
    level(2,.03);check(mix.Report().started==1 && mix.Voices().front().gain<.03,"attack");
    level(3,.018);check(!mix.Voices().front().releasing,"hold");
    level(4,.01);check(mix.Voices().front().releasing,"release");
    for (int i=5;i<121;++i) level(i,0);
    check(mix.Voices().empty(),"drain");
    SoundConfig c;c.voices=33;check(!mix.Configure(c),"limit");
    c.voices=0;check(mix.Configure(c),"mute");
    level(1,.2);check(mix.Voices().empty(),"no voice");
}
void invalid()
{
    WaterSound mix;
    auto a=frame(2);
    a.inputs={source()};check(mix.Submit(a),"first");
    auto b=frame(3);b.inputs={source()};b.inputs[0].position.x=NAN;
    check(!mix.Submit(b) && mix.Voices().size()==1,"nan");
    b.inputs[0].position={};b.inputs[0].occlusion=2;
    check(!mix.Submit(b) && !mix.Submit(frame(1)),"invalid");
    b.inputs.clear();check(mix.Submit(b) && !mix.Report().started,"atomic");
}
void heat()
{
    ThermalChamber c;
    HeatSetup s;s.waterK=333.15;
    check(c.Reset(s)==HeatStatus::Ok,"start");
    HeatInput u;
    u.mixingM3s=.0015;u.evaporationM3s=.001;u.condensationM3s=.002;
    unsigned hits=0;
    for (int i=1;i<=240;++i) {
        check(c.Step(.05,u),"heat step");
        auto f=frame(i);f.dt=.05;f.time=.05*i;
        CollectHeat(c,8,0,{},f);
        for (auto e:f.inputs) {
            check(e.kind==SoundKind::Drop && e.impulseNs>0,"drip");++hits;
        }
    }
    check(hits>0 && std::abs(hits*.0001-c.Sample().ledger.returnedKg)<1.e-10,"drips");
}
void independent()
{
    Rig a(Rain),b(Rain);
    WaterSound mix;
    for (int i=0;i<960;++i) {
        auto f=a.next();
        b.next();
        check(mix.Submit(f),"enabled");
        std::vector<std::int16_t> pcm;
        check(mix.Render(pcm),"pcm");
    }
    const auto x=a.area.Save();
    check(!x.empty() && x==b.area.Save(),"T14");
}
void timeline(int mode)
{
    std::vector<std::int16_t> reference;
    std::vector<std::uint64_t> ids;
    for (int fps:{30,60,120}) {
        Rig rig(mode);
        WaterSound mix;
        std::vector<std::int16_t> audio,block;
        std::vector<std::uint64_t> events;
        for (int frameIndex=0;frameIndex<8*fps;++frameIndex) {
            for (int j=0;j<120/fps;++j) {
                const auto f=rig.next();
                check(mix.Submit(f) && mix.Render(block) && block.size()==800,"block");
                events.push_back(f.tick);
                for (auto& v:mix.Voices()) {events.push_back(v.serial);events.push_back(v.source.id);}
                audio.insert(audio.end(),block.begin(),block.end());
            }
        }
        check(mix.Voices().empty() && std::any_of(audio.begin(),audio.end(),[](auto x){return x!=0;}),"signal");
        if (fps==30) {reference=audio;ids=events;}
        else check(reference==audio && ids==events,"B4");
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view s=argv[1];
    if (s=="Contact") isolated();
    else if (s=="Budget") budget();
    else if (s=="Listener") listener();
    else if (s=="Occlusion") shield();
    else if (s=="Restore") restore();
    else if (s=="Envelope") curve();
    else if (s=="Invalid") invalid();
    else if (s=="Heat") heat();
    else if (s=="Independence") independent();
    else {
        for (int i=0;i<Count;++i) if (s==names[i]) {timeline(i);return 0;}
        return 1;
    }
}
