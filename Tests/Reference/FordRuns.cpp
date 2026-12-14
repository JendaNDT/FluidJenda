// Controlled spatial refinement downstream of the closed dam. Run with
// one output CSV path. --bed isolates terrain, time step, inlet and gauge
// effects in the local domain using the original 25 cm discharge series.
#include "Channel.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <type_traits>
#include <vector>

namespace
{
using Lab::Channel;
using Lab::Valley;
using Lab::Hydrograph;
using Clock=std::chrono::steady_clock;

struct Frame {
    double depth;
    Lab::Closure low, high;
};
using Trace=std::vector<Frame>;

bool step(Valley& v,double q)
{
    return Lab::SetInflow(v.field,v.field.section,0,v.tick,q) && v.Tick() && v.field.crossed==0;
}
bool step(Channel& v,double q) { return v.Tick(q); }
Frame sample(const Valley& v) { return {v.ford,v.routes[0][0],v.routes[1][0]}; }
Frame sample(const Channel& v) { return {v.ford,v.routes[0],v.routes[1]}; }

bool compare(const Trace& a,const Trace& b)
{
    if (a.size()!=601 || a.size()!=b.size()) return false;
    double gap=0;
    for (std::size_t t=0;t<a.size();++t) {
        gap=std::max(gap,std::abs(a[t].depth-b[t].depth));
        if (a[t].low.closed!=b[t].low.closed || a[t].high.closed!=b[t].high.closed ||
            a[t].low.clearFrom!=b[t].low.clearFrom || a[t].high.clearFrom!=b[t].high.clearFrom) {
            std::cerr << "Decision or timer mismatch at tick " << t << '\n';
            return false;
        }
    }
    std::cerr << "Peak depth difference over the minute: " << gap << " m\n";
    return gap<=.001;
}

template<class Domain>
bool run(Domain& v, std::string_view name, int rep, const Hydrograph& q, Trace& trace, std::ostream& out, bool blocks=false)
{
    {
        Domain warm=v;
        for (int i=0;i<10;++i) if (!step(warm,q[i])) return false;
    }
    const auto& f=v.field;
    const double base=f.Volume();
    double expected=0,elapsed=0;
    trace.clear();
    trace.reserve(601);
    for (int t=0;t<=600;++t) {
        const double rate=t>0 && t<=static_cast<int>(q.size())?q[t-1]:0;
        long long ns=0;
        if (t>0) {
            const auto start=Clock::now();
            if (!step(v,rate)) {
                std::cerr << name << " dx=" << f.dx << " failed at tick " << t << '\n';
                return false;
            }
            ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
            elapsed+=static_cast<double>(ns)*1e-9;
            expected+=rate*.1;
        }
        const auto row=sample(v);
        trace.push_back(row);
        const double volume=f.Volume()-base;
        const double error=std::abs(volume+f.lost-f.added);
        double banks=0, sectionError=0;
        if constexpr (std::is_same_v<Domain,Channel>) {
            banks=v.BankDepth();
            double beforeFord=0;
            for (int j=0;j<f.ny;++j) for (int i=0;i<f.section;++i)
                beforeFord+=f.cells[j*f.nx+i].water.h*f.dx*f.dx;
            sectionError=std::abs(beforeFord+f.crossed-f.added);
        }
        if (!(banks==0 && std::abs(f.added-expected)<1.e-7 && error<1.e-7 && sectionError<1.e-7 &&
              std::isfinite(row.depth) && row.depth>=0)) return false;
        out << name << ',' << rep << ',' << f.dx << ',' << f.nx << ',' << f.ny << ',' << t << ','
            << rate << ',' << row.depth << ',' << row.low.closed << ',' << row.low.clearFrom << ','
            << row.high.closed << ',' << row.high.clearFrom << ',' << f.added << ',' << volume << ','
            << f.lost << ',' << error << ',' << banks << ',' << f.crossed << ',' << sectionError << ','
            << f.steps << ',' << ns;
        if constexpr (std::is_same_v<Domain,Channel>) {
            if (blocks) out << ',' << v.BlockDepth();
        }
        out << '\n';
    }
    out.flush();
    std::cerr << name << " dx=" << f.dx << " pass " << rep << " took " << elapsed << " s\n";
    return out.good();
}

bool bedStudy(std::ostream& out, const Hydrograph& q)
{
    using Bed=Channel::Bed;
    using Extent=Channel::Extent;
    using Timing=Channel::Timing;
    using Inlet=Channel::Inlet;
    Trace base,other;
    auto measure=[&](Channel channel,std::string_view name,Trace& trace,int rep=1) {
        return run(channel,name,rep,q,trace,out,true);
    };
    return measure(Channel(8,Extent::Local,Bed::Parent25),"parent",base) &&
           measure(Channel(4),"native",other) &&
           measure(Channel(8),"native",other) &&
           measure(Channel(8,Extent::Extended,Bed::Parent25),"parent_extended",other) &&
           compare(base,other) &&
           measure(Channel(4,Extent::Local,Bed::Native,Timing::Fixed4ms),"fixed",other) &&
           measure(Channel(8,Extent::Local,Bed::Parent25,Timing::Fixed4ms),"parent_fixed",other) &&
           measure(Channel(8,Extent::Local,Bed::Native,Timing::Fixed4ms),"fixed",other) &&
           measure(Channel(8,Extent::Local,Bed::Parent25,Timing::Fixed4ms,Inlet::Width25),
                   "parent_wide_fixed",other) &&
           measure(Channel(8,Extent::Local,Bed::Parent25),"parent",other,2) && compare(base,other);
}

bool experiment(std::ostream& out, bool bed)
{
    out << std::setprecision(17)
        << "domain,run,dx_m,nx,ny,tick,Q_m3_s,B_m,closed20,clear20_s,closed30,clear30_s,"
           "added_m3,storage_change_m3,out_m3,budget_error_m3,bank_m,section_m3,section_error_m3,steps,elapsed_ns"
        << (bed ? ",block_m\n" : "\n");
    Hydrograph q{};
    if (!Lab::RecordPulse(q)) return false;
    if (bed) return bedStudy(out,q);
    Trace full,local,extended;
    {
        Valley v(4);
        if (!run(v,"full",1,q,full,out)) return false;
        Channel cropped(4);
        if (!run(cropped,"local",1,q,local,out) || !compare(full,local)) return false;
        Channel wider(4,Channel::Extent::Extended);
        if (!run(wider,"extended",1,q,extended,out) || !compare(full,extended)) return false;
    }
    for (int rep=1;rep<=3;++rep) {
        for (int res:{2,4,8}) {
            if (rep==1 && res==4) continue;
            Channel cropped(res);
            if (!run(cropped,"local",rep,q,local,out)) return false;
            if (rep==1 && res==8) {
                Channel wider(res,Channel::Extent::Extended);
                if (!run(wider,"extended",1,q,extended,out) || !compare(local,extended)) return false;
            }
        }
    }
    return true;
}
}

int main(int argc,char** argv)
{
    const bool bed=argc>1 && std::string_view(argv[1])=="--bed";
    if (argc!=(bed?3:2)) { std::cerr << "Usage: FordRuns [--bed] output.csv\n"; return 2; }
    std::ofstream out(argv[argc-1]);
    return out && experiment(out,bed)?0:1;
}
