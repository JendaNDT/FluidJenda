#include "../Gravity/Measurement.h"
#include "../Return/Excursion.h"

namespace {
using namespace GravityLab;

int simulate(const HeldBlockState& initial, int offsetUm, int leg, bool quick, std::ostream& out) {
    // At 480 Hz the 150 ms leg has 72 equal steps. The short lattice
    // test changes only the duration, keeping the endpoints and step size.
    const ReturnLab::Excursion path{offsetUm<0?-1:1,leg,quick?2:300};
    const double ratio=std::abs(offsetUm)/2500.;
    Recorder boundary;
    ParticleLiquid water;
    if (!water.Reset(blockSettings(initial.radius),initial.samples)) return 6;
    for (int frame=1;frame<=path.releaseDelay();++frame) {
        double bottom=0,top=0,bottomDensity=0,topDensity=0,net=0;
        for (int i=1;i<=8;++i) {
            const int step=8*(frame-1)+i;
            const double gap=initial.gap+ratio*path.position(step/8.);
            if (!boundary.block.place(gap,2.025)) return 7;
            boundary.calls=0;
            boundary.faces={};
            if (!water.Step(dt,&boundary) || boundary.calls!=count*(passes+1) ||
                !close(water.Time(),dt*step) || !close(water.Volume(),.013122)) return 8;
            const auto impulses=read(water);
            if (step==1 && !offsetUm)
                for (int k=0;k<4;++k)
                    if (!close(impulses[k],initial.reference[k])) return 9;
            const auto [force,density,lower,lowerD]=impulses;
            const double upper=lower-force, upperD=lowerD-density;
            if (!close(lower-lowerD,boundary.faces[0].sum) ||
                !close(upper-upperD,boundary.faces[1].sum)) return 10;
            bottom+=lower;
            top+=upper;
            bottomDensity+=lowerD;
            topDensity+=upperD;
            net+=force;
            const double r=water.ContactRadius()-1.e-10;
            for (const auto& a:water.Particles()) {
                const auto p=a.position;
                const Point3 delta{std::max(0.,std::abs(p.x-.165)-.075),
                                   std::max(0.,std::abs(p.y-.135)-.075),
                                   std::max(0.,std::abs(p.z-boundary.block.mid)-.045)};
                if (!(delta.SquaredLength()>=r*r)) return 11;
            }
        }
        double speed2=0;
        int below=0;
        for (const auto& a:water.Particles()) {
            speed2+=a.velocity.SquaredLength();
            const auto p=a.position;
            if (std::abs(p.x-.165)<.075 && std::abs(p.y-.135)<.075 &&
                p.z<boundary.block.mid-.045) ++below;
        }
        out<<offsetUm/1000.<<','<<frame<<','<<1000*(initial.gap+ratio*path.position(frame))
           <<','<<60*bottom<<','<<60*top<<','<<60*bottomDensity<<','<<60*topDensity
           <<','<<60*net<<','<<1000*std::sqrt(speed2/count)<<','<<below
           <<','<<1.e6*water.Volume()<<'\n';
    }
    return out?0:12;
}
}

int main(int argc,char** argv) {
    using namespace GravityLab;
    const bool quick=argc==5 && std::string(argv[4])=="lattice";
    // Default and short lattice modes keep the v51 command line intact.
    int leg=quick?2:9;
    if (argc==5 && !quick) {
        const std::string ms=argv[4];
        if (ms=="150") leg=9;
        else if (ms=="300") leg=18;
        else if (ms=="600") leg=36;
        else return 2;
    } else if (argc!=4 && !quick) return 2;
    int offset=1;
    for (int value:{0,-500,500,-1000,1000,-2500,2500})
        if (std::to_string(value)==argv[3]) offset=value;
    if (offset==1) return 2;
    HeldBlockState state;
    if (!state.load(argv[1],quick)) return 3;
    // Check the uninterrupted first step on a separate copy before branching.
    Block block;
    ParticleLiquid control;
    if (!block.place(state.gap,2.025) || !control.Reset(blockSettings(state.radius),state.samples) ||
        !control.Step(dt,&block)) return 4;
    const auto actual=read(control);
    for (int k=0;k<4;++k)
        if (!close(actual[k],state.reference[k])) return 5;
    std::ofstream out(argv[2]);
    out<<std::setprecision(std::numeric_limits<double>::max_digits10)
       <<"offset_mm,frame,gap_mm,bottom_N,top_N,bottom_density_N,top_density_N,"
         "water_N,rms_mm_s,below_ml,total_ml\n";
    const int result=simulate(state,offset,leg,quick,out);
    out.close();
    return out?result:12;
}
