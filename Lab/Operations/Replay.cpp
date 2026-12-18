#include "Fixtures.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <string>
#include <system_error>

namespace {
using namespace Operations;
using Path=std::filesystem::path;
constexpr int duration=36000;
struct Settings {
    int scale=1, modes=24;
    double step() const { return 1./(600*scale); }
    Region pool() const {
        auto water=rain(modes,600*scale);
        if (modes>24) check(water.ResizeGrid(true),"fine grid");
        return water;
    }
};
struct Observation {
    double height=0,speed=0,wall=0,z=0,v=0,x=0,u=0,energy=0,bodyEnergy=0,volume=0;
    std::uint64_t last=0;
};
struct Run {
    Settings cfg;
    Region water,body;
    explicit Run(Settings setup={}) : cfg(setup),water(setup.pool()),body(boat(setup.modes)) {}
    Observation sample() const {
        const auto& r=body.tank->Read();
        const auto& w=*water.waves;
        const double t=w.Time();
        const auto pair=ProbeWaterBatch(water.View(),{{1.535,2.305,3,t,0},{1.,2.305,3,t,0}},
                                        SurfaceKind::WithWaves);
        check(pair[0].hasWaves && pair[1].hasWaves && t==r.time,"coherent clock");
        return {pair[0].height-7.12,pair[0].verticalSpeed,pair[1].elevation,r.z,r.v,r.hullX,
                r.hullSpeed,w.EnergyJ(),r.totalJ,water.Volume(),
                water.lastEvents.empty()?0:water.lastEvents.back().id};
    }
    void step() {
        check(water.Step(cfg.step()) && body.Step(cfg.step(),body.tick<360u*cfg.scale),"advance");
        check(std::abs(water.Volume()-.064802)<1.e-11,"transfer balance");
    }
};
void save(const Region& s,const Path& file)
{
    const auto bytes=s.Save();
    check(!bytes.empty(),"encoded");
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    check(out.flush().good(),"saved");
}
void restore(Region& s,const Path& file,std::uint32_t map)
{
    std::error_code error;
    const auto length=std::filesystem::file_size(file,error);
    check(!error && length<=96*1024*1024,"checkpoint size");
    std::ifstream in(file,std::ios::binary);
    Region::Bytes bytes(std::istreambuf_iterator<char>(in),{});
    check(bytes.size()==length && s.Restore(bytes,map) && bytes==s.Save(),"decoded");
}
struct Difference {
    double height=0,velocity=0,position=0,energy=0,volume=0;
    void observe(const Observation& a,const Observation& b) {
        height=std::max({height,std::abs(a.height-b.height),std::abs(a.wall-b.wall)});
        velocity=std::max({velocity,std::abs(a.speed-b.speed),std::abs(a.u-b.u),std::abs(a.v-b.v)});
        position=std::max({position,std::abs(a.z-b.z),std::abs(a.x-b.x)});
        energy=std::max({energy,std::abs(a.energy-b.energy),std::abs(a.bodyEnergy-b.bodyEnergy)});
        volume=std::max(volume,std::abs(a.volume-b.volume));
        check(a.last==b.last,"event order");
    }
};
void row(std::ostream& log,int run,int n,double dt,const Observation& a)
{
    log<<run<<','<<n<<','<<n*dt<<','<<a.height<<','<<a.speed<<','<<a.wall<<','<<a.z<<','<<a.v
       <<','<<a.x<<','<<a.u<<','<<a.energy<<','<<a.bodyEnergy<<','<<a.volume<<','<<a.last<<'\n';
}

// Read foreign checkpoints without overwriting them. Only the local round trip
// must match bytes. Compare trajectories with an independent, native simulation.
void importCheck(const Path& dir)
{
    Difference diff;
    for (int j=1;j<=3;++j) {
        Run native,loaded;
        restore(loaded.water,dir/("water"+std::to_string(j)+".fjrg"),610);
        restore(loaded.body,dir/("body"+std::to_string(j)+".fjrg"),611);
        const auto start=loaded.water.tick;
        check(start==loaded.body.tick &&
              (j==1?start==96:j==2?start==150:start>150 && start<600),"import tick");
        while (native.water.tick<start) native.step();
        for (int i=0;i<=duration;++i) {
            if (i) { native.step();loaded.step(); }
            if (i%10==0) diff.observe(native.sample(),loaded.sample());
            if (!native.water.lastEvents.empty()) {
                check(!loaded.water.lastEvents.empty(),"missing event");
                const auto& a=native.water.lastEvents.back();
                const auto& b=loaded.water.lastEvents.back();
                check(a.id==b.id && a.tick==b.tick,"import event");
            } else check(loaded.water.lastEvents.empty(),"unexpected event");
        }
    }
    std::cout<<"import height_m="<<diff.height<<" position_m="<<diff.position
             <<" speed_m_s="<<diff.velocity<<" volume_m3="<<diff.volume<<" energy_J="<<diff.energy<<'\n';
    check(diff.height<=.0001 && diff.position<=.0001 && diff.velocity<=.0001 &&
          diff.volume<=1.e-11 && diff.energy<=1.e-8,"import tolerance");
}
}
int main(int argc,char** argv)
{
    if (argc==3 && std::string(argv[1])=="--check") {importCheck(argv[2]);return 0;}
    Settings cfg;
    if (argc==3 && std::string(argv[2])=="--half") cfg.scale=2;
    else if (argc==3 && std::string(argv[2])=="--fine") cfg.modes=48;
    else if (argc!=2) return 1;
    const int steps=duration*cfg.scale;
    const double dt=cfg.step();
    const Path dir(argv[1]);
    std::filesystem::create_directories(dir);
    std::ofstream log(dir/"replay.csv"),result(dir/"resume.csv"),events(dir/"events.csv");
    log<<"run,tick,time_s,gauge_m,speed_m_s,wall_m,z_m,v_m_s,hull_m,u_m_s,waves_J,tank_J,volume_m3,last_id\n"<<std::setprecision(17);
    result<<"run,start_tick,seconds,height_error_m,speed_error_m_s,position_error_m,energy_error_J,volume_error_m3,last_id,same_bytes\n"<<std::setprecision(17);
    events<<"run,tick,id,time_s,mass_kg,pressure_Ns\n"<<std::setprecision(17);
    // Find the last tick before the first wall signal above 10 micrometres.
    int beforeWall=0;
    {
        auto scout=cfg.pool();
        for (int i=1;i<=600*cfg.scale;++i) {
            check(scout.Step(dt),"scout");
            WaveSample q;
            check(scout.waves->Sample(0,.305,q),"wall");
            if (std::abs(q.elevation)>=1.e-5) {beforeWall=i-1;break;}
        }
    }
    const int starts[]={0,96*cfg.scale,150*cfg.scale,beforeWall};
    check(beforeWall>starts[2],"first reflection");
    std::vector<Observation> reference(beforeWall+steps+1);
    Region::Bytes waterEnd[4],bodyEnd[4];
    for (int j=0;j<=3;++j) {
        Run run(cfg);
        const auto file=[&](const char* type,int i){return dir/(type+std::to_string(i)+".fjrg");};
        if (j) {
            restore(run.water,file("water",j),610);restore(run.body,file("body",j),611);
            check(run.water.tick==std::uint64_t(starts[j]) && run.body.tick==run.water.tick,"tick");
        }
        Difference diff;
        const int stop=(j?starts[j]:beforeWall)+steps;
        for (int i=starts[j];i<=stop;++i) {
            if (i!=starts[j]) run.step();
            if (!j) for (int k=1;k<=3;++k) {
                if (i==starts[k]) {save(run.water,file("water",k));save(run.body,file("body",k));}
                if (i==starts[k]+steps) {waterEnd[k]=run.water.Save();bodyEnd[k]=run.body.Save();}
            }
            if (i>starts[j]) for (const auto& e:run.water.lastEvents) if (e.tick==run.water.tick)
                events<<j<<','<<e.tick<<','<<e.id<<','<<e.time<<','<<e.mass<<','<<e.pressure<<'\n';
            if (i%(10*cfg.scale)==0 || i==starts[1] || i==beforeWall || i==starts[1]+steps || i==beforeWall+steps) {
                const auto a=run.sample();
                if (j) diff.observe(reference[i],a); else reference[i]=a;
                row(log,j,i,dt,a);
            }
        }
        if (j) {
            const bool exact=!waterEnd[j].empty() && !bodyEnd[j].empty() &&
                run.water.Save()==waterEnd[j] && run.body.Save()==bodyEnd[j];
            result<<j<<','<<starts[j]<<",60,"<<diff.height<<','<<diff.velocity<<','<<diff.position<<','
                  <<diff.energy<<','<<diff.volume<<','<<run.sample().last<<','<<exact<<std::endl;
            check(exact && diff.height==0 && diff.velocity==0 && diff.position==0 &&
                  diff.volume==0 && diff.energy==0 && run.sample().last==2,"exact continuation");
        }
    }
    check(result.flush() && log.flush() && events.flush(),"report");
}
