#include "Fixtures.h"
#include "Valley.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace {
using namespace Operations;
void near(double x,double y,double eps=1.e-11) {check(std::abs(x-y)<=eps,"tolerance");}
void readings()
{
    auto s=pool();
    check(s.waves->AddMode(1,1,.001,.02),"mode");
    s.revision=1234;
    const WaterQuery q{1.15,2.1,3,.125,.125};
    const auto base=ProbeWater(s.View(),q);
    check(base.hasCurrent && !base.hasWaves && base.hasColumn && base.hasSurface &&
          base.status==WaterStatus::Wet && base.revision==1234 && base.region==42 && base.layer==3,"metadata");
    near(base.height,7.12);near(base.bottomPressure,1177.2);near(base.age,.125);
    near(base.viscosity,.001);
    const auto kind=SurfaceKind::WithWaves;
    const std::vector<WaterQuery> qs{q,{1,2,7,0,0},{1,2,3,.25,.125},{1,2,3,-.25,1},{NAN,2,3,0,0}};
    const auto batch=ProbeWaterBatch(s.View(),qs,kind);
    check(batch.size()==5 && batch[1].status==WaterStatus::Outside &&
          batch[2].status==WaterStatus::Stale && batch[3].status==WaterStatus::Invalid &&
          batch[4].status==WaterStatus::Invalid,"status");
    for (std::size_t i=0;i<qs.size();++i) {
        const auto one=ProbeWater(s.View(),qs[i],kind);
        near(one.height,batch[i].height,0);
        check(one.status==batch[i].status && one.hasColumn==(i==0),"batch");
    }
    const auto& r=batch[0];
    near(r.elevation,.00075);near(r.depth,.12075);near(r.height,7.12075);
    near(r.normal.SquaredLength(),1.);near(r.bottomPressure,1000*9.81*.12075);
    near(r.verticalSpeed,.015);near(r.current.z,0);
    check(r.normal.x>0 && r.normal.y>0 && r.hasWaves,"wave data");
    check(s.waves->Advance(.1) && ProbeWater(s.View(),q,kind).status==WaterStatus::Invalid,"clock");
    auto b=boat();
    const auto body=ProbeWater(b.View(),{.25,.25,3,0,0},kind);
    check(!body.hasCurrent && body.hasWaves,"tank current");
    near(body.height,b.tank->Read().level);
}
void wall()
{
    auto s=pool();
    for (int j=0;j<20;++j) for (int i=0;i<30;++i) {
        auto& c=s.grid->cells[j*30+i];
        if (i==j) c.solid=true;
        if (i>=j) c.water={};
    }
    for (int j=1;j<20;++j) {
        const double x=1+.03*j,y=2+.03*(j+.5);
        check(ProbeWater(s.View(),{x-.001,y,3,0,0}).status==WaterStatus::Wet,"wet side");
        check(ProbeWater(s.View(),{x+.001,y,3,0,0}).status==WaterStatus::Outside,"diagonal");
        const auto dry=ProbeWater(s.View(),{x+.031,y,3,0,0},SurfaceKind::WithWaves);
        check(dry.status==WaterStatus::Dry && !dry.hasSurface && dry.hasColumn,"dry side");
        check(ProbeWater(s.View(),{x-.001,y,3,0,0},SurfaceKind::WithWaves).status==
            WaterStatus::Invalid,"unsupported waves");
    }
    s.waves.reset();
    check(s.Step(.1),"sealed step");
    for (int j=0;j<20;++j) for (int i=j;i<30;++i) near(s.grid->cells[30*j+i].water.h,0,0);
}
void sources()
{
    for (int fps:{30,60,120}) {
        Region s;
        s.grid=std::make_unique<Flow>(1,1,1,FluidMaterial::Oil());
        s.grid->sources.push_back({.37,.83,1,1,0});
        for (int n=0;n<fps/2;++n) check(s.Step(1./fps),"source step");
        const auto bytes=s.Save();
        Region resume;check(resume.Restore(bytes,1) && resume.Save()==bytes,"mid-source");
        for (int n=0;n<fps/2;++n) check(s.Step(1./fps) && resume.Step(1./fps),"source resume");
        near(resume.Volume(),.46);
        check(resume.Save()==s.Save(),"no duplicate");
        const auto r=ProbeWater(resume.View(),{.5,.5,0,1.1,.2});
        check(r.materialId==2 && r.status==WaterStatus::Wet,"oil");
        near(r.viscosity,.065);near(r.bottomPressure,900*9.81*.46);
    }
    Lab::Valley v;
    v.Ramp(.75);
    for (int i=0;i<4;++i) check(v.Tick(),"legacy");
    const auto bytes=v.Encode();
    auto old=Lab::Valley::Decode(bytes);
    check(old && old->Encode()==bytes,"v1");
    Region r;check(!r.Restore(bytes,1),"different formats");
    for (int i=0;i<600;++i) check(v.Tick() && old->Tick(),"legacy 60s");
    check(v.Encode()==old->Encode(),"T09");
}
void details()
{
    auto s=rain();
    check(s.waves->AddMode(2,1,.0002,.002) && s.waves->AddMode(16,3,.0001,.001),"lod modes");
    const double E=s.waves->EnergyJ(),V=s.Volume();
    const auto before=s.Save();
    check(s.SetDistance(50) && s.detail.RenderStride()==2 && s.detail.EffectPeriod()==4,"presentation");
    near(s.waves->EnergyJ(),E,0);
    check(s.SetDistance(35,true) && s.detail.distant && s.detail.removedJ>0,"hysteresis");
    const double kept=s.waves->EnergyJ();
    for (int i=0;i<100;++i) {
        check(s.SetDistance(i%2?50:20,true) && s.ResizeGrid(i%2==0),"transition");
        near(V,s.Volume());near(E,s.waves->EnergyJ()+s.detail.removedJ);near(s.waves->EnergyJ(),kept);
        check(s.pending.size()==2 && s.particleIds.empty(),"ownership");
    }
    const auto saved=s.Save();
    Region second;check(second.Restore(saved,s.map) && second.Save()==saved && saved!=before,"lod roundtrip");
    s.grid->cells[0].east=1;
    const auto count=s.grid->cells.size();
    check(!s.ResizeGrid(true) && s.grid->cells.size()==count,"reject sill");
    auto b=boat();const auto same=b.Save();
    check(!b.SetDistance(90,true) && b.Save()==same,"no tank truncation");
    Region q;q.grid=std::make_unique<Flow>(2,2,.02);
    for (int i=0;i<4;++i) q.grid->cells[i].water={.1*(i+1),.01*i,-.005*i};
    check(q.ResizeGrid(false),"restrict");
    auto w=q.grid->cells[0].water;
    near(w.h,.25);near(w.qx,.015);near(w.qy,-.0075);
}
void dropConflict()
{
    const LiquidParticle a{{.275,.305,.3248},{}};
    auto empty=pool();
    ParticleSettings cfg;
    cfg.spacing=.01;
    cfg.upper={.91,.61,.4};
    empty.drops.emplace();
    check(empty.drops->Prepare(cfg),"init drops");
    const auto init=empty.Save();
    check(!init.empty() && empty.QueueDrop(a,0),"first drop");
    const auto prior=empty.Save();
    check(!empty.CanReceive(a) && !empty.QueueDrop(a,0) && empty.Save()==prior,"duplicate reservation");
    auto b=a;
    b.position.y+=.959*cfg.spacing;
    check(!empty.QueueDrop(b,0) && empty.nextId==2,"near duplicate");
    b.position.y=a.position.y+.961*cfg.spacing;
    check(empty.QueueDrop(b,0) && empty.pending.back().id==2,"outside exclusion");
    check(empty.Step(.001) && empty.particleIds.size()==2,"compatible batch");
    const auto flight=empty.Save();
    check(!flight.empty() && !empty.QueueDrop(a,empty.tick) && empty.Save()==flight,"active conflict");
    check(empty.Restore(prior,610) && empty.Step(.001),"isolated flight");
    const auto donor=empty.Save();
    Region receiver;
    check(receiver.Restore(init,610) && receiver.Step(.001),"aligned receiver");
    receiver.id=84;
    const auto incoming=empty.drops->Particles().front();
    check(receiver.CanReceive(incoming,2) && receiver.QueueDrop(a,2),"reserve destination");
    const auto before=receiver.Save();
    check(!empty.MoveDropTo(receiver,1,2) && empty.Save()==donor &&
          receiver.Save()==before,"no donor loss");
    check(empty.MoveDropTo(receiver,1,500) && empty.particleIds.empty(),"transfer later");
    Region edge;
    check(edge.Restore(init,610),"edge setup");
    LiquidParticle c=a;
    c.position.x=.96*cfg.spacing;
    check(edge.QueueDrop(c,0),"edge first");
    c.position.x*=2;
    check(edge.QueueDrop(c,0) && !edge.Save().empty() && edge.Step(.001),"exact injection gap");
    check(empty.Restore(prior,610) && empty.QueueDrop(a,500),"same site later");
    const auto saved=empty.Save();
    Region resumed;
    check(!saved.empty() && resumed.Restore(saved,610),"restore separated times");
    // Reproduce a v2 file accepted by the former writer. The final pending
    // record ends with dueTick, XYZ and velocity, then zero events and checksum.
    auto legacy=saved;
    check(legacy.size()>=64 && legacy[legacy.size()-64]==(500&255),"v2 due offset");
    std::fill_n(legacy.end()-64,8,0);
    std::uint32_t hash=2166136261u;
    for (std::size_t i=0;i<legacy.size()-4;++i) hash=(hash^legacy[i])*16777619u;
    for (int i=0;i<4;++i) legacy[legacy.size()-4+i]=std::uint8_t(hash>>(8*i));
    check(!resumed.Restore(legacy,610) && resumed.Save()==saved,"conflicting v2 rollback");
    empty.pending.back().dueTick=0;
    check(empty.Save().empty(),"codec rejects simultaneous destinations");
    const double volume=resumed.Volume();
    std::uint64_t last=0;
    for (int i=0;i<800;++i) {
        check(resumed.Step(.001),"scheduled flight");
        for (const auto& event:resumed.lastEvents) if (event.tick==resumed.tick)
            check(event.id==++last,"one impact per id");
    }
    check(last==2 && resumed.pending.empty() && resumed.particleIds.empty(),"two impacts");
    near(resumed.Volume(),volume);
    check(resumed.Restore(prior,610) && resumed.QueueDrop(a,1) && resumed.Step(.001),"future overlap");
    const auto waiting=resumed.Save();
    std::uint64_t blocked=0;
    check(!waiting.empty() && resumed.Restore(waiting,610) &&
          !resumed.StepDrops(.001,&blocked) && blocked==2 && resumed.Save()==waiting,"identify blocked id");
    check(!resumed.DelayPendingFrom(1,1) && !resumed.DelayPendingFrom(2,UINT64_MAX) &&
          resumed.Save()==waiting,"invalid delay rollback");
    check(resumed.DelayPendingFrom(blocked,499) && resumed.pending.front().dueTick==500 &&
          resumed.nextId==3 && resumed.StepDrops(.001,&blocked) && blocked==0,"reschedule with same id");
    for (int i=2;i<800;++i) check(resumed.Step(.001),"recovered flight");
    check(resumed.lastEvents.size()==1 && resumed.lastEvents[0].id==2 &&
          resumed.pending.empty() && resumed.particleIds.empty(),"delayed arrival");
    near(resumed.Volume(),volume);
}
void transfer()
{
    auto a=rain(),b=pool();
    b.drops.emplace();
    ParticleSettings q;q.spacing=.01;q.upper={.91,.61,.4};
    check(b.drops->Prepare(q),"prepare");
    check(a.Step(.001) && b.Step(.001),"aligned");
    const auto prior=a.Save(),dest=b.Save();
    check(!a.MoveDropTo(b,1,1) && a.Save()==prior && b.Save()==dest,"same owner");
    b.id=777;
    const double v=a.Volume()+b.Volume();
    check(a.MoveDropTo(b,1,2) && !a.MoveDropTo(b,1,2),"move once");
    near(v,a.Volume()+b.Volume());
    check(a.particleIds.empty() && b.pending.size()==1,"pending owner");
    Region c;
    check(c.Restore(b.Save(),610),"in transit");
    for (int i=0;i<300;++i) check(c.Step(.001) && a.Step(.001),"arrive");
    check(c.lastEvents.size()==1 && a.lastEvents.empty() && c.pending.empty(),"single impact");
    near(v,a.Volume()+c.Volume());
}
void render()
{
    auto a=boat(),b=boat();
    std::vector<double> heights;
    int effects=0;
    for (int i=0;i<600;++i) {
        check(a.Step(1./600,i<360) && b.Step(1./600,i<360),"two paths");
        const bool far=(i/100)%2;
        check(b.SetDistance(far?50:20),"switch view");
        if (b.EffectsDue()) ++effects;
        if (i%10==0) {
            check(b.SurfaceFrame(96,64,heights),"draw");
            const int nx=far?48:96,ny=far?32:64;
            check(heights.size()==std::size_t(nx*ny),"resolution");
            const auto view=b.View();
            const auto r=ProbeWater(view,{.9*4.5/nx,.6*7.5/ny,3,b.tank->Read().time,0},SurfaceKind::WithWaves);
            check(r.hasSurface,"vertex query");
            near(heights[7*nx+4],r.height);
        }
        near(a.tank->Read().waveJ,b.tank->Read().waveJ,0);
        near(a.tank->Read().hullX,b.tank->Read().hullX,0);
        near(a.tank->Read().z,b.tank->Read().z,0);
    }
    check(effects==375,"effect cadence");
    auto saved=b.Save();
    Region restored;
    check(restored.Restore(saved,611) && restored.detail.distant && restored.Save()==saved,"boat detail");
}
void corruption()
{
    auto s=rain();
    check(s.Step(.001),"pending");
    const auto orig=s.Save();check(!orig.empty(),"encode");
    const auto reject=[&](const Region::Bytes& a) {
        check(!s.Restore(a,s.map) && s.Save()==orig,"rollback");
    };
    reject({});
    check(!s.Restore(orig,s.map+1) && s.Save()==orig,"wrong map");
    auto a=orig;a.pop_back();reject(a);
    a=orig;a.push_back(0);reject(a);
    a=orig;a[111]^=1;reject(a);
    for (std::size_t offset:{0,4,8,12,16,20,24,44,72,92,93,113,129,133,137,141,145,149}) {
        a=orig;
        std::fill_n(a.begin()+offset,4,255);
        std::uint32_t h=2166136261u;
        for (std::size_t i=0;i<a.size()-4;++i) h=(h^a[i])*16777619u;
        for (int i=0;i<4;++i) a[a.size()-4+i]=std::uint8_t(h>>(8*i));
        reject(a);
    }
    auto unprepared=pool();
    unprepared.drops.emplace();
    check(!unprepared.QueueDrop({{.3,.3,.3},{}},0),"unprepared owner");
    auto invalid=rain();
    invalid.pending.back().particle.velocity.x=1;
    check(invalid.Save().empty(),"horizontal transfer");
    invalid.pending.back().particle.velocity.x=0;
    invalid.pending.back().id=invalid.pending.front().id;
    check(invalid.Save().empty(),"duplicate transfer");
    auto other=rain();
    check(other.QueueRain(.24,610),"generated");
    const auto checkpoint=other.Save();
    check(other.Restore(checkpoint,610) && other.QueueRain(.24,660),"random resume");
    auto direct=rain();
    check(direct.QueueRain(.24,610) && direct.QueueRain(.24,660) && other.Save()==direct.Save(),"same order");
    const auto unchanged=direct.Save();
    check(!direct.QueueRain(-1,670) && !direct.Step(.1) && direct.Save()==unchanged,"failed tick");
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const std::string_view s=argv[1];
    if (s=="Readings") readings();
    else if (s=="DropConflict") dropConflict();
    else if (s=="Wall") wall();
    else if (s=="Sources") sources();
    else if (s=="Detail") details();
    else if (s=="Transfer") transfer();
    else if (s=="Render") render();
    else if (s=="Corrupt") corruption();
    else return 1;
}
