#include "Measurement.h"

namespace {
using namespace GravityLab;

bool write(std::ostream& out,std::ostream& map,int gravity,int pass,
           const std::array<Face,2>& faces,const Totals& sums) {
    const auto [net,density,lower,lowerD]=sums;
    const double upper=lower-net,upperD=lowerD-density;
    if (!close(lower-lowerD,faces[0].sum) || !close(upper-upperD,faces[1].sum))
        return false;
    out<<gravity<<','<<pass<<','<<faces[0].sum<<','<<lowerD<<','<<faces[1].sum
       <<','<<upperD<<','<<lower<<','<<upper<<','<<net<<'\n';
    for (int i=0;i<side*side;++i)
        map<<gravity<<','<<pass<<','<<i%side<<','<<i/side<<','
           <<faces[0].bins[i]<<','<<faces[1].bins[i]<<'\n';
    return out && map;
}

int run(const char* path,const std::string& base,bool quick,bool noPairs,bool wallDensity) {
    HeldBlockState state;
    if (!state.load(path,quick)) return 3;
    auto settings=blockSettings(state.radius);
    Block block;
    ParticleLiquid reference;
    if (!block.place(state.gap,2.025) || !reference.Reset(settings,state.samples) ||
        !reference.Step(dt,&block)) return 4;
    const auto actual=read(reference);
    for (int k=0;k<4;++k)
        if (!close(actual[k],state.reference[k])) return 5;

    // Apply interventions only after validating the unmodified checkpoint.
    if (noPairs) settings.separation.strength=0;

    std::ofstream out(base+".csv"),map(base+"-map.csv");
    out<<std::setprecision(std::numeric_limits<double>::max_digits10)
       <<"gravity,pass,bottom_contact_Ns,bottom_density_Ns,top_contact_Ns,top_density_Ns,"
         "bottom_Ns,top_Ns,water_Ns\n";
    map<<std::setprecision(std::numeric_limits<double>::max_digits10)
       <<"gravity,pass,x,y,bottom_Ns,top_Ns\n";
    for (int gravity:{1,0}) {
        if (!gravity) settings.gravity={};
        // Shorter replays expose cumulative impulses after each iteration.
        // Every replay starts from exactly the same ordered set of positions.
        for (int pass=1;pass<=passes;++pass) {
            settings.iterations=pass;
            ParticleLiquid water;
            Recorder recorder;
            recorder.block.supportPercent=wallDensity?50:0;
            if (!recorder.block.place(state.gap,2.025) || !water.Reset(settings,state.samples))
                return 6;
            water.ZeroVelocities();
            if (!water.Step(dt,&recorder) || recorder.calls!=count*(pass+1) ||
                water.Time()!=dt || !close(water.Volume(),.013122)) return 7;
            for (const auto& a:water.Particles()) {
                auto p=a.position;
                if (!block.Project(p,water.ContactRadius()) ||
                    !((p-a.position).SquaredLength()<=1.e-20)) return 8;
            }
            if (pass==1) {
                const auto& faces=recorder.prediction;
                const double up=faces[0].sum;
                if (!write(out,map,gravity,0,faces,{up-faces[1].sum,0,up,0})) return 9;
            }
            if (!write(out,map,gravity,pass,recorder.faces,read(water))) return 9;
        }
    }
    out.close();
    map.close();
    return out && map?0:10;
}
}
int main(int argc,char** argv) {
    const bool quick=argc>=4 && std::string(argv[3])=="lattice";
    if (argc<3) return 2;
    bool noPairs=false,wallDensity=true;
    for (int i=quick?4:3;i<argc;++i) {
        const std::string option=argv[i];
        if (option=="no-pairs" && !noPairs) noPairs=true;
        else if (option=="no-wall-density" && wallDensity) wallDensity=false;
        else return 2;
    }
    return run(argv[1],argv[2],quick,noPairs,wallDensity);
}
