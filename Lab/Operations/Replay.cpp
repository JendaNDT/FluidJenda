#include "Fixtures.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <string>

namespace {
using namespace Operations;
using Path=std::filesystem::path;
constexpr double dt=1./600;
constexpr int duration=36000;
struct Observation {
    double height=0,speed=0,wall=0,z=0,v=0,x=0,u=0,energy=0,bodyEnergy=0,volume=0;
    std::uint64_t last=0;
};
struct Run {
    Region water=rain(),body=boat();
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
        check(water.Step(dt) && body.Step(dt,body.tick<360),"advance");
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
    std::ifstream in(file,std::ios::binary);
    Region::Bytes bytes(std::istreambuf_iterator<char>(in),{});
    check(s.Restore(bytes,map) && bytes==s.Save(),"decoded");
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
void row(std::ostream& log,int run,int n,const Observation& a)
{
    log<<run<<','<<n<<','<<n*dt<<','<<a.height<<','<<a.speed<<','<<a.wall<<','<<a.z<<','<<a.v
       <<','<<a.x<<','<<a.u<<','<<a.energy<<','<<a.bodyEnergy<<','<<a.volume<<','<<a.last<<'\n';
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    const Path dir(argv[1]);
    std::filesystem::create_directories(dir);
    std::ofstream log(dir/"replay.csv"),result(dir/"resume.csv"),events(dir/"events.csv");
    log<<"run,tick,time_s,gauge_m,speed_m_s,wall_m,z_m,v_m_s,hull_m,u_m_s,waves_J,tank_J,volume_m3,last_id\n"<<std::setprecision(17);
    result<<"run,start_tick,seconds,height_error_m,speed_error_m_s,position_error_m,energy_error_J,volume_error_m3,last_id,same_bytes\n"<<std::setprecision(17);
    events<<"run,tick,id,time_s,mass_kg,pressure_Ns\n"<<std::setprecision(17);
    // Find the last tick before the first wall signal above 10 micrometres.
    int beforeWall=0;
    {
        auto scout=rain();
        for (int i=1;i<=600;++i) {
            check(scout.Step(dt),"scout");
            WaveSample q;
            check(scout.waves->Sample(0,.305,q),"wall");
            if (std::abs(q.elevation)>=1.e-5) {beforeWall=i-1;break;}
        }
    }
    const int starts[]={0,96,150,beforeWall};
    check(beforeWall>150,"first reflection");
    std::vector<Observation> reference(beforeWall+duration+1);
    Region::Bytes waterEnd[4],bodyEnd[4];
    for (int j=0;j<=3;++j) {
        Run run;
        const auto file=[&](const char* type,int i){return dir/(type+std::to_string(i)+".fjrg");};
        if (j) {
            restore(run.water,file("water",j),610);restore(run.body,file("body",j),611);
            check(run.water.tick==std::uint64_t(starts[j]) && run.body.tick==run.water.tick,"tick");
        }
        Difference diff;
        const int stop=(j?starts[j]:beforeWall)+duration;
        for (int i=starts[j];i<=stop;++i) {
            if (i!=starts[j]) run.step();
            if (!j) for (int k=1;k<=3;++k) {
                if (i==starts[k]) {save(run.water,file("water",k));save(run.body,file("body",k));}
                if (i==starts[k]+duration) {waterEnd[k]=run.water.Save();bodyEnd[k]=run.body.Save();}
            }
            if (i>starts[j]) for (const auto& e:run.water.lastEvents) if (e.tick==run.water.tick)
                events<<j<<','<<e.tick<<','<<e.id<<','<<e.time<<','<<e.mass<<','<<e.pressure<<'\n';
            if (i%10==0 || i==96 || i==beforeWall || i==96+duration || i==beforeWall+duration) {
                const auto a=run.sample();
                if (j) diff.observe(reference[i],a); else reference[i]=a;
                row(log,j,i,a);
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
