#include "TankRun.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>

namespace {
using namespace FluidJenda;

// První souvislá cesta kapaliny od otevřeného stavidla k podlaze tůně.
// Procházíme jen sousedy se společnou průchozí stěnou.
bool contact(const MacGrid& grid,int gate,int sill,int lift) {
    const auto& c=grid.Config();
    std::vector<bool> seen(c.nx*c.ny*c.nz);
    std::vector<int> queue;
    auto visit=[&](int i,int j,int k) {
        const auto* cell=grid.Cell(i,j,k);
        if(!cell || i<gate || cell->alpha<.5 || !cell->beta) return;
        const int id=(k*c.ny+j)*c.nx+i;
        if(!seen[id]) { seen[id]=true; queue.push_back(id); }
    };
    for(int k=sill;k<sill+lift;++k) for(int j=0;j<c.ny;++j)
        if(grid.Face(MacAxis::X,gate,j,k)->areaM2>0 && grid.Cell(gate-1,j,k)->alpha>=.5)
            visit(gate,j,k);
    for(std::size_t n=0;n<queue.size();++n) {
        const int id=queue[n],i=id%c.nx,j=id/c.nx%c.ny,k=id/c.nx/c.ny;
        if(!k) return true;
        for(int d=0;d<3;++d) for(int s:{-1,1}) {
            const int a=d==0,b=d==1,z=d==2;
            if(grid.Face(MacAxis(d),i+(s>0)*a,j+(s>0)*b,k+(s>0)*z)->areaM2>0)
                visit(i+s*a,j+s*b,k+s*z);
        }
    }
    return false;
}

// Průměrná výška souvislé vrstvy od místního dna ve stejně širokých pásech.
double level(const MacGrid& grid,int start,int width,int bottom) {
    const auto& c=grid.Config();
    double total=0;
    for(int i=start;i<start+width;++i) for(int j=0;j<c.ny;++j) {
        for(int k=bottom;k<c.nz;++k) {
            const auto& cell=*grid.Cell(i,j,k);
            if(cell.alpha<1.e-6) break;
            total+=cell.alpha;
        }
    }
    return c.dx*(bottom+total/(width*c.ny));
}

template<int S>
int measure(int frames,double cap) {
    using Run=Lab::TankModel<S>;
    Run run;
    if(!run.Start()) return 1;
    double initial=0,previous=0,elapsed=0;
    bool hit=false;
    std::cout<<"cas_s,dx_mm,limit_ms,podkroky,min_ms,max_ms,dopad,prutok_l_s,proteklo_l,horni_mm,dolni_mm,objem_l,chyba_m3,cas_vypoctu_s\n";
    for(int n=0;n<=frames;++n) {
        if(n) {
            const auto start=std::chrono::steady_clock::now();
            auto result=run.Step(cap);
            elapsed+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
            if(!result) { std::cerr<<"Krok "<<n<<" selhal: "<<result.reason<<"\n"; return 2; }
        }
        auto state=run.world.AcquireSnapshot();
        const auto& g=*state->Find(69);
        const auto& stats=g.Projection();
        if(state->time!=n*Run::Dt || state->events.size()!=(n==1?1u:0u) ||
           (n==1 && (state->events.front().id!=1 || state->events.front().time!=Run::Dt)) ||
           (cap && stats.maxDt>cap+1.e-12) || !(std::abs(g.VolumeM3()-.891)<=1.e-9)) return 3;
        double upstream=0;
        for(int k=Run::Sill;k<Run::Z;++k) for(int j=0;j<Run::Y;++j) for(int i=0;i<Run::Gate;++i)
            upstream+=g.Cell(i,j,k)->alpha;
        upstream*=Run::H*Run::H*Run::H*1000;
        if(!n) initial=previous=upstream;
        if(!hit) hit=contact(g,Run::Gate,Run::Sill,Run::Lift);
        std::cout<<std::setprecision(12)<<state->time<<','<<Run::H*1000<<','<<(cap?cap:Run::Dt)*1000
            <<','<<stats.steps<<','<<stats.minDt*1000<<','<<stats.maxDt*1000<<','<<hit
            <<','<<(previous-upstream)/Run::Dt<<','<<initial-upstream
            <<','<<1000*level(g,5*S,2*S,Run::Sill)<<','<<1000*level(g,34*S,2*S,0)
            <<','<<g.VolumeM3()*1000<<','<<g.VolumeM3()-.891<<','<<elapsed<<std::endl;
        previous=upstream;
    }
    if(frames>=45 && !hit) { std::cerr<<"Proud nedosahl tune.\n"; return 4; }
    return 0;
}
}

int main(int argc,char** argv) {
    if(argc!=4) { std::cerr<<"TankComparison <1|2|3> <mez podkroku v ms, 0 pro automatiku> <pocet kroku>\n"; return 1; }
    const int scale=std::atoi(argv[1]),frames=std::atoi(argv[3]);
    const double cap=std::atof(argv[2])*.001;
    if(frames<1 || frames>6000 || !(cap>=0 && cap<=.01)) return 1;
    if(scale==1) return measure<1>(frames,cap);
    if(scale==2) return measure<2>(frames,cap);
    if(scale==3) return measure<3>(frames,cap);
    return 1;
}
