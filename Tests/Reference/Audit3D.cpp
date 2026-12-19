// Standalone diagnostic. No production changes, no timing thresholds in CI.
#include "Fixtures.h"
#include "FluidJenda/SurfaceExchange.h"
#include "Valley.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <utility>

namespace {
using namespace FluidJenda;
using Operations::check;
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
void stats(const char* label, int run, int size, double seconds, std::size_t steps,
           std::vector<double>& samples, double error, double volume) {
    std::sort(samples.begin(),samples.end());
    double sum=0;
    for (double t:samples) sum+=t;
    const auto n=samples.size();
    std::cout<<label<<','<<run<<','<<size<<','<<seconds<<','<<steps<<','<<n<<','
             <<(samples[(n-1)/2]+samples[n/2])*.5<<','<<samples[(95*n+99)/100-1]<<','
             <<samples.back()<<','<<sum/(1000*seconds)<<','<<error<<','<<volume<<'\n';
}
void valley(bool breach,int run) {
    Lab::Valley v(2);
    if (breach) v.Breach(); else v.Pulse();
    std::vector<double> samples;
    double error=0;
    for (int i=0;i<120;++i) {
        const auto start=Clock::now();
        check(v.Tick(),"valley step");
        samples.push_back(ms(start));
        const auto& g=v.field;
        error=std::max(error,std::abs(g.Volume()+g.lost-g.added-v.initial));
    }
    stats(breach?"breach":"gate",run,int(v.field.cells.size()),v.field.time,
          v.field.steps,samples,error,v.initial);
}
void particles(int n,int run) {
    ParticleSettings s;
    s.spacing=.4/n;
    s.upper={.4,.4,.8};
    s.mirrorWalls=true;
    std::vector<LiquidParticle> state;
    for(int k=0;k<n;++k) for(int j=0;j<n;++j) for(int i=0;i<n;++i)
        state.push_back({Point3{i+.5,j+.5,k+.5}*s.spacing,{}});
    ParticleLiquid fluid;
    check(fluid.Reset(s,std::move(state)),"PBF reset");
    const double volume=fluid.Volume();
    std::vector<double> samples;
    double error=0;
    for(int k=0;k<35;++k) {
        const auto start=Clock::now();
        check(fluid.Step(.001),"PBF step");
        if(k>=5) samples.push_back(ms(start));
        error=std::max(error,std::abs(fluid.Volume()-volume));
    }
    stats("pbf",run,int(fluid.Particles().size()),.030,30,samples,error,volume);
}
void probes() {
    auto pool=Operations::pool();
    ParticleSettings cfg;
    cfg.spacing=.01;
    cfg.upper={.91,.61,.4};
    pool.drops.emplace();
    check(pool.drops->Prepare(cfg),"drop setup");
    const LiquidParticle a{{.275,.305,.3248},{}};
    const bool first=pool.QueueDrop(a,0);
    const bool second=pool.QueueDrop(a,0);
    const auto bytes=pool.Save();
    const bool step=pool.Step(.001);
    const bool retry=pool.Step(.0005);
    std::cerr<<"overlap: first="<<first<<" second="<<second<<" save_bytes="<<bytes.size()
             <<" step="<<step<<" retry="<<retry<<" tick="<<pool.tick<<'\n';
    Flow f(2,1,1);
    f.cells[0].water={0,1,0};
    f.cells[1].water={1,0,0};
    std::size_t index=0;
    double level=0;
    const bool column=SurfaceExchange{}.Column(f,{.5,.5,0},index,level);
    const bool accepted=f.Step(.01);
    std::cerr<<"dry_with_flux: column="<<column<<" step="<<accepted
             <<" depth_after_m="<<f.cells[0].water.h<<'\n';
    Lab::Valley v(2);
    v.Pulse();
    const bool complete=v.Tick([](const Flow&){return false;});
    std::cerr<<"observer_refusal: tick_result="<<complete<<" field_s="<<v.field.time
             <<" tick="<<v.tick<<" crossed_m3="<<v.field.crossed<<'\n';
}
}
int main() {
    std::cerr<<std::setprecision(12);
    probes();
    std::cout<<std::setprecision(12)
             <<"case,run,size,sim_s,steps,samples,median_ms,p95_ms,max_ms,cpu_wall_per_sim_s,max_abs_balance_m3,initial_m3\n";
    for(int i=1;i<=3;++i) {
        valley(false,i);
        valley(true,i);
        for(int n:{10,20,30}) particles(n,i);
    }
    return std::cout.good()?0:1;
}
