// Reference readings for the unmodified B crossing sampled every 100 ms.
// --measure also saves an untimed series and separate per-tick timings.
#include "Valley.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
struct Reading {
    double arrival=-1, peak=0, peakTime=-1;
    void sample(double h,double time) {
        if (arrival<0 && h>=.02) arrival=time;
        if (h>peak) { peak=h; peakTime=time; }
    }
    void print(std::ostream& out) const { out << ',' << arrival << ',' << peak << ',' << peakTime; }
};

// Diagnostic only. Sample the same transverse coordinates on all grids instead
// of taking the nearest cell centre. Do not feed this result back into the game.
double trackMaximum(const FluidJenda::Flow& f, double x)
{
    double peak=0;
    for (double offset:{-.8,.8}) {
        const double cell=(x+offset)/f.dx-.5;
        const int i=static_cast<int>(cell);
        const double fraction=cell-i;
        for (int j=static_cast<int>(6/f.dx);j<static_cast<int>(58/f.dx);++j) {
            const auto idx=j*f.nx+i;
            peak=std::max(peak,(1-fraction)*f.cells[idx].water.h+fraction*f.cells[idx+1].water.h);
        }
    }
    return peak;
}

// Isolate sensitivity downstream. Record the 25 cm outlet hydrograph at
// 100 ms intervals. Then feed the same flow into the first 6 m wide strip
// of the channel with a closed dam on all grids, counting it as external input.
bool commonInflow()
{
    std::array<double,200> hydrograph{};
    {
        Lab::Valley source(4);
        source.Pulse();
        for (auto& q:hydrograph) {
            if (!source.Tick() || !(source.discharge>0)) return false;
            q=source.discharge;
        }
    }
    std::cout << std::setprecision(12)
              << "dx_m,added_m3,B02_s,Bmax_m,Bmax_s,B20_close_s,B20_reopen_s,"
                 "B30_close_s,B30_reopen_s,max_input_error_m3,max_budget_error_m3\n";
    for (int res:{1,2,4}) {
        Lab::Valley v(res);
        auto& f=v.field;
        Reading b;
        double expected=0, inputError=0, budgetError=0;
        double close[2]={-1,-1}, reopen[2]={-1,-1};
        for (int t=0;t<600;++t) {
            f.sources.clear();
            if (t<static_cast<int>(hydrograph.size())) {
                const double q=hydrograph[static_cast<std::size_t>(t)];
                expected+=.1*q;
                for (int j=29*res;j<35*res;++j) {
                    const double rate=q/(6*res);
                    f.sources.push_back({t*.1,(t+1)*.1,rate,rate,j*f.nx+f.section});
                }
            }
            if (!v.Tick() || f.crossed!=0) return false;
            b.sample(v.ford,f.time);
            inputError=std::max(inputError,std::abs(f.added-expected));
            budgetError=std::max(budgetError,std::abs(f.Volume()+f.lost-f.added-v.initial));
            for (int p=0;p<2;++p) {
                if (v.routes[p][0].closed) {
                    if (reopen[p]>=0) return false;
                    if (close[p]<0) close[p]=f.time;
                } else if (close[p]>=0 && reopen[p]<0) reopen[p]=f.time;
            }
        }
        if (!(inputError<1.e-7 && budgetError<1.e-7) || reopen[0]<0 || reopen[1]<0) return false;
        std::cout << f.dx << ',' << f.added;
        b.print(std::cout);
        for (int p=0;p<2;++p) std::cout << ',' << close[p] << ',' << reopen[p];
        std::cout << ',' << inputError << ',' << budgetError << '\n';
    }
    return true;
}

struct Outputs {
    std::ostream* summary;
    std::ostream* series;
    std::ostream* times;
    void headers() const {
        if (summary) *summary << std::setprecision(12)
            << "case,dx_m,initial_m3,A60_m,B02_s,Bmax_m,Bmax_s,C02_s,Cmax_m,Cmax_s,crossed_m3,storage_m3,out_m3,max_error_m3\n";
        if (series) *series << std::setprecision(15)
            << "case,dx_m,t_s,opening,breach_start_s,A_m,B_m,C_m,storage_m3,crossed_m3,out_m3,error_m3,"
               "Q_m3_s,wet_m2,reservoir_error_m3,B20,C20,B30,C30,B_linear_m,C_linear_m,steps\n";
        if (times) *times << "case,dx_m,tick,steps,elapsed_ns\n";
    }
};

bool run(int resolution, std::string_view mode, const Outputs& out)
{
    using Clock=std::chrono::steady_clock;
    Lab::Valley v(resolution);
    auto& f=v.field;
    if (mode=="pulse20") v.Pulse();
    if (mode=="breach") v.Breach();
    if (out.times) {
        Lab::Valley warmup=v;
        for (int i=0;i<10;++i) if (!warmup.Tick()) return false;
    }
    Reading b,c;
    double maxError=0;
    for (int tick=0;tick<=600;++tick) {
        if (tick) {
            const auto steps=f.steps;
            const auto begin=Clock::now();
            if (!v.Tick()) return false;
            const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-begin);
            if (out.times) *out.times << mode << ',' << f.dx << ',' << tick << ','
                                      << f.steps-steps << ',' << ns.count() << '\n';
        }
        b.sample(v.ford,f.time);
        c.sample(v.bypass,f.time);
        const double volume=f.Volume();
        const double err=std::abs(volume+f.lost-f.added-v.initial);
        if (!(err<1.e-7)) return false;
        maxError=std::max(maxError,err);
        if (out.series) {
            double upstream=0,wet=0;
            for (int j=0;j<f.ny;++j) for (int i=0;i<f.nx;++i) {
                const auto h=f.cells[j*f.nx+i].water.h;
                if (i<f.section) upstream+=h*f.dx*f.dx;
                else if (h>=.02) wet+=f.dx*f.dx;
            }
            const double mismatch=std::abs(upstream+f.crossed-v.initial);
            if (!(mismatch<1.e-7)) return false;
            auto& series=*out.series;
            series << mode << ',' << f.dx << ',' << f.time << ',' << v.gate << ','
                   << v.breachStart << ',' << v.gaugeA << ',' << v.ford << ',' << v.bypass << ','
                   << volume << ',' << f.crossed << ',' << f.lost << ',' << err << ','
                   << v.discharge << ',' << wet << ',' << mismatch;
            for (const auto& pair:v.routes) for (const auto& route:pair) series << ',' << route.closed;
            series << ',' << trackMaximum(f,65) << ',' << std::max(0.,trackMaximum(f,102)-.65)
                   << ',' << f.steps << '\n';
        }
    }
    if (out.summary) {
        auto& summary=*out.summary;
        summary << mode << ',' << f.dx << ',' << v.initial << ',' << v.gaugeA;
        b.print(summary); c.print(summary);
        summary << ',' << f.crossed << ',' << f.Volume() << ',' << f.lost << ',' << maxError << '\n';
    }
    return mode=="closed" ? b.peak==0 && c.peak==0 && f.crossed==0 : b.arrival>=0 && f.crossed>0;
}
}

int main(int argc, char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--inflow") return commonInflow()?0:1;
    std::ofstream summary,series,times;
    Outputs out{&std::cout,nullptr,nullptr};
    if (argc==2 && std::string_view(argv[1])=="--series") out={nullptr,&std::cout,nullptr};
    else if (argc==3 && std::string_view(argv[1])=="--measure") {
        const std::filesystem::path dir(argv[2]);
        summary.open(dir/"ValleyRuns.csv");
        series.open(dir/"series.csv");
        times.open(dir/"times.csv");
        if (!summary || !series || !times) return 2;
        out={&summary,&series,&times};
    } else if (argc>1) return 2;
    out.headers();
    for (int res:{1,2,4}) for (auto mode:{"closed","pulse20","breach"}) {
        if (!run(res,mode,out)) {
            std::cerr << "Failed: " << res << " cells/m, " << mode << '\n';
            return 1;
        }
        if (out.times) {
            summary.flush(); series.flush(); times.flush();
            if (!summary || !series || !times) return 1;
            std::cerr << "Completed " << mode << " at " << 1./res << " m\n";
        }
    }
    return 0;
}
