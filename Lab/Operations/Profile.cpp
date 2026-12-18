#include "Fixtures.h"
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <new>
#include <string_view>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

namespace {
// Instrument regular C++ allocations only in this single-threaded tool.
// The prefix maintains the alignment guaranteed by malloc.
struct alignas(std::max_align_t) Prefix {std::size_t n;};
std::size_t allocations=0,live=0,peakBytes=0;
}
void* operator new(std::size_t n)
{
    if (n>SIZE_MAX-sizeof(Prefix)) throw std::bad_alloc();
    auto* p=static_cast<Prefix*>(std::malloc(sizeof(Prefix)+n));
    if (!p) throw std::bad_alloc();
    ::new(p) Prefix{n};live+=n;peakBytes=std::max(peakBytes,live);++allocations;
    return p+1;
}
void operator delete(void* ptr) noexcept
{
    if (ptr) {auto* p=static_cast<Prefix*>(ptr)-1;live-=p->n;std::free(p);}
}
void operator delete(void* ptr,std::size_t) noexcept {::operator delete(ptr);}
void* operator new[](std::size_t n) {return ::operator new(n);}
void operator delete[](void* p) noexcept {::operator delete(p);}
void operator delete[](void* p,std::size_t) noexcept {::operator delete(p);}

namespace {
using namespace Operations;
using Clock=std::chrono::steady_clock;
using Stamp=Clock::time_point;
double ms(Stamp a,Stamp b) {return std::chrono::duration<double,std::milli>(b-a).count();}
std::size_t peakProcess()
{
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS p{};
    return GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p))?p.PeakWorkingSetSize:0;
#else
    rusage u{};
    if (getrusage(RUSAGE_SELF,&u)!=0) return 0;
#ifdef __APPLE__
    return u.ru_maxrss;
#else
    return std::size_t(u.ru_maxrss)*1024;
#endif
#endif
}
struct Frame {
    double physics=0,samples=0,mesh=0,copy=0,save=0,work=0,wait=0,wall=0;
    std::size_t count=0,peak=0,size=0,particles=0;
};
struct Workload {
    Region scene=boat();
    ParticleLiquid cloud;
    std::vector<WaterQuery> queries;
    std::vector<double> height,vertices;
    std::vector<SurfaceReading> batch;
    double witness=0;
    Workload() {
        // Separate closed 3D domain, 4x4x4 particles with the same drift.
        ParticleSettings settings;
        settings.spacing=.01;settings.gravity={};settings.upper={.20,.20,.20};
        std::vector<LiquidParticle> particles;
        for (int i=0;i<64;++i)
            particles.push_back({{.05+(i%4)*.0102,.05+((i/4)%4)*.0102,.05+(i/16)*.0102},{.0005,0,0}});
        check(cloud.Reset(settings,std::move(particles)),"particle block");
        queries.resize(32);
        for (int i=0;i<32;++i) queries[i]={.14+i*.018,.30,scene.layer,0,0};
    }
    Frame run(int mode,bool save) {
        Frame f;
        const auto startAlloc=allocations;
        peakBytes=live;
        const auto begin=Clock::now();
        if (mode) {
            for (int step=0;step<10;++step)
                check(scene.Step(1./600,scene.tick<360) && cloud.Step(1./600),"profile step");
            f.particles=cloud.Particles().size();
        }
        const auto a=Clock::now();
        if (mode) {
            for (auto& q:queries) q.TimeSeconds=scene.tank->Read().time;
            batch=ProbeWaterBatch(scene.View(),queries,SurfaceKind::WithWaves);
            check(batch.back().hasWaves,"profile queries");
            witness+=batch.back().height;
        }
        const auto b=Clock::now();
        if (mode==2) check(scene.tank->Waves().Heights(96,64,height),"mesh");
        const auto c=Clock::now();
        if (mode) {
            auto copy=batch;
            if (mode==2) vertices=height;
            witness+=copy.front().depth+(vertices.empty()?0:vertices[3072]);
        }
        const auto d=Clock::now();
        if (mode && save) {
            const auto bytes=scene.Save();
            f.size=bytes.size();
            check(f.size>0,"tank checkpoint");
        }
        const auto finish=Clock::now();
        f.physics=ms(begin,a);f.samples=ms(a,b);f.mesh=ms(b,c);f.copy=ms(c,d);
        f.save=f.size?ms(d,finish):0;f.work=ms(begin,finish);f.count=allocations-startAlloc;f.peak=peakBytes;
        return f;
    }
};
}

int profileOperations(int argc,char** argv)
{
    if (argc<3 || argc>4) return 1;
    const bool paced=argc==4 && std::string_view(argv[3])=="--paced";
    const bool quick=argc==4 && std::string_view(argv[3])=="--quick";
    if (argc==4 && !paced && !quick) return 1;
    const int frames=quick?120:7200;
    const std::filesystem::path dir(argv[2]);
    std::filesystem::create_directories(dir);
    std::ofstream raw(dir/"frames.csv"),summary(dir/"profile.csv");
    raw<<"mode,run,frame,physics_ms,query_ms,mesh_ms,copy_ms,save_ms,work_ms,sleep_ms,wall_ms,allocations,peak_bytes,checkpoint_bytes,particles\n"<<std::setprecision(10);
    summary<<"mode,run,modes,particles,bodies,queries,frames,elapsed_s,sim_per_wall,peak_process_bytes,metric,median,p95,p99,max\n"<<std::setprecision(10);
    for (int mode:{1,2,0}) for (int run=1;run<=(quick?1:3);++run) {
        const char* name=mode==0?"empty":mode==1?"physics":"mesh";
        {Workload warm;for (int i=0;i<120;++i) warm.run(mode,i%60==0);}
        Workload task;
        std::vector<Frame> trace(frames);
        const auto start=Clock::now();
        for (int i=0;i<frames;++i) {
            const auto before=Clock::now();
            auto& f=trace[i];
            f=task.run(mode,(i+1)%60==0);
            const auto ready=Clock::now();
            if (paced) std::this_thread::sleep_until(start+std::chrono::nanoseconds((i+1)*1000000000LL/60));
            const auto end=Clock::now();
            f.wall=ms(before,end);f.wait=paced?ms(ready,end):0;
        }
        const double seconds=ms(start,Clock::now())/1000;
        const auto rss=peakProcess();
        for (int i=0;i<frames;++i) {
            const auto& f=trace[i];
            raw<<name<<','<<run<<','<<i<<','<<f.physics<<','<<f.samples<<','<<f.mesh<<','<<f.copy<<','
               <<f.save<<','<<f.work<<','<<f.wait<<','<<f.wall<<','<<f.count<<','<<f.peak<<','<<f.size<<','<<f.particles<<'\n';
        }
        const auto report=[&](const char* key,auto member,bool positive=false) {
            std::vector<double> a;
            for (const auto& f:trace) if (!positive || f.*member>0) a.push_back(double(f.*member));
            if (a.empty()) return;
            std::sort(a.begin(),a.end());
            summary<<name<<','<<run<<','<<(mode?383:0)<<','<<(mode?64:0)<<','<<(mode?2:0)<<','<<(mode?32:0)
                   <<','<<frames<<','<<seconds<<','<<(frames/60.)/seconds<<','<<rss<<','<<key<<','
                   <<.5*(a[(a.size()-1)/2]+a[a.size()/2])<<','<<a[(95*a.size()+99)/100-1]<<','
                   <<a[(99*a.size()+99)/100-1]<<','<<a.back()<<'\n';
        };
        report("physics_ms",&Frame::physics);report("queries_ms",&Frame::samples);
        report("mesh_ms",&Frame::mesh);report("copy_ms",&Frame::copy);report("work_ms",&Frame::work);
        report("save_ms",&Frame::save,true);report("wait_ms",&Frame::wait);report("wall_ms",&Frame::wall);
        report("allocations",&Frame::count);report("peak_bytes",&Frame::peak);report("checkpoint_bytes",&Frame::size,true);
        check(raw.flush() && summary.flush(),"profile output");
        std::cout<<name<<" run "<<run<<" elapsed "<<seconds<<" s witness "<<task.witness<<std::endl;
    }
    return 0;
}
