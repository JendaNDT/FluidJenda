#include "../Gravity/Measurement.h"

namespace {
using namespace GravityLab;
constexpr int ticks=48;

int measure(const HeldBlockState& state,int percent,std::ostream& out) {
    ParticleLiquid water;
    if (!water.Reset(blockSettings(state.radius),state.samples)) return 6;
    water.ZeroVelocities(); // exactly once, before the continuous trajectory
    Recorder recorder;
    if (!recorder.block.place(state.gap,2.025)) return 6;
    recorder.block.supportPercent=percent;
    for (int tick=1;tick<=ticks;++tick) {
        recorder.faces={};
        recorder.calls=0;
        if (!water.Step(dt,&recorder) || recorder.calls!=count*(passes+1) ||
            !close(water.Time(),tick*dt) || !close(water.Volume(),.013122)) return 7;
        double speed2=0;
        const double radius=water.ContactRadius()-1.e-10;
        for (const auto& a:water.Particles()) {
            const auto p=a.position;
            const Point3 delta{std::max(0.,std::abs(p.x-.165)-.075),
                               std::max(0.,std::abs(p.y-.135)-.075),
                               std::max(0.,std::abs(p.z-recorder.block.mid)-.045)};
            if (!(delta.SquaredLength()>=radius*radius)) return 8;
            speed2+=a.velocity.SquaredLength();
        }
        const auto [net,density,lower,lowerD]=read(water);
        const double upper=lower-net,upperD=lowerD-density;
        const double bottomC=recorder.faces[0].sum,topC=recorder.faces[1].sum;
        if (!close(lower-lowerD,bottomC) || !close(upper-upperD,topC)) return 9;
        out<<percent<<','<<tick<<','<<1000*water.Time()<<','<<bottomC/dt<<','<<lowerD/dt
           <<','<<topC/dt<<','<<upperD/dt<<','<<lower/dt<<','<<upper/dt<<','<<net/dt
           <<','<<1000*std::sqrt(speed2/count)<<','<<1.e6*water.Volume()<<'\n';
    }
    return out?0:10;
}
}

int main(int argc,char** argv) {
    using namespace GravityLab;
    // With an explicit percentage, verify and continue a matching preparation.
    const bool quick=argc>=4 && std::string(argv[3])=="lattice";
    const int next=quick?4:3;
    int prepared=0;
    if (argc==next+1) {
        const std::string value=argv[next];
        if (value!="40" && value!="50" && value!="60") return 2;
        prepared=std::stoi(value);
    } else if (argc!=next) return 2;
    HeldBlockState state;
    if (!state.load(argv[1],quick)) return 3;
    Block block;
    if (prepared) block.supportPercent=prepared;
    ParticleLiquid reference;
    if (!block.place(state.gap,2.025) || !reference.Reset(blockSettings(state.radius),state.samples) ||
        !reference.Step(dt,&block)) return 4;
    const auto actual=read(reference);
    for (int k=0;k<4;++k)
        if (!close(actual[k],state.reference[k])) return 5;
    std::ofstream out(argv[2]);
    out<<std::setprecision(std::numeric_limits<double>::max_digits10)
       <<"percent,tick,time_ms,bottom_contact_N,bottom_density_N,top_contact_N,top_density_N,"
         "bottom_N,top_N,water_N,rms_mm_s,total_ml\n";
    for (int p:{40,50,60}) {
        if (prepared && p!=prepared) continue;
        const int error=measure(state,p,out);
        if (error) return error;
    }
    out.close();
    return out?0:10;
}
