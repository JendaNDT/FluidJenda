#include "Cases.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>

namespace {
using namespace SoundLab;
using Path=std::filesystem::path;
constexpr const char* labels[]={"drop","foot","brook","fall","pour","boil"};
void word(std::ostream& out,unsigned n,int bytes)
{
    for (int i=0;i<bytes;++i) out.put(char((n>>(8*i))&255));
}
void wave(std::ostream& out,unsigned seconds)
{
    const unsigned size=seconds*WaterSound::Rate*4;
    out.write("RIFF",4);word(out,36+size,4);out.write("WAVEfmt ",8);word(out,16,4);
    word(out,1,2);word(out,2,2);word(out,WaterSound::Rate,4);word(out,WaterSound::Rate*4,4);
    word(out,4,2);word(out,16,2);out.write("data",4);word(out,size,4);
}
void run(const Path& root,int mode,int rate,int grid,bool full,std::ofstream& stats,std::ofstream& track)
{
    const auto path=root/(std::string(names[mode])+"-"+std::to_string(rate)+"-"+std::to_string(grid));
    std::filesystem::create_directories(path);
    Rig rig(mode,rate,grid);
    WaterSound sound;
    std::ofstream timeline(path/"timeline.csv"),sources,voices,audio;
    timeline<<"tick,time_s,inputs,active,starts,merged,skipped,stolen,underwater,submerged,depth_m,cutoff_Hz,"
               "flow_m3s,fall_m,air_fraction,fill,material,watts,impulse_Ns,foot_depth_m,speed_mps,peak,rms\n"<<std::setprecision(13);
    if (full) {
        audio.open(path/"audio.wav",std::ios::binary);
        wave(audio,8);
        sources.open(path/"sources.csv");
        sources<<"tick,time_s,region,layer,kind,id,x_m,y_m,z_m,material,impulse_Ns,depth_m,speed_mps,flow_m3s,"
                 "slope,turbulence,fall_m,air_fraction,fill,watts,occlusion\n"<<std::setprecision(13);
        voices.open(path/"voices.csv");
        voices<<"tick,serial,kind,id,age_s,contacts,gain,pitch,pan,cutoff_Hz,release\n"<<std::setprecision(13);
    }
    unsigned starts=0,merged=0,skipped=0,stolen=0,peakVoices=0,total=0;
    int first=-1,last=-1,firstSample=-1;
    double peak=0,power=0;
    std::vector<std::int16_t> pcm;
    for (int n=0;n<8*rate;++n) {
        const auto f=rig.next();
        check(sound.Submit(f),"accepted frame");
        const auto& r=sound.Report();
        const auto& v=sound.Voices();
        total+=unsigned(f.inputs.size());
        starts+=r.started;merged+=r.merged;skipped+=r.skipped;stolen+=r.stolen;
        peakVoices=std::max(peakVoices,unsigned(v.size()));
        if (!v.empty()) {
            if (first<0) first=n;
            last=n;
        }
        check(sound.Render(pcm) && pcm.size()==2*WaterSound::Rate/rate,"audio block");
        double squares=0,high=0,pressure=0;
        for (std::size_t k=0;k<pcm.size();++k) {
            if (full) {word(audio,unsigned(pcm[k]),2);word(track,unsigned(pcm[k]),2);}
            const double value=pcm[k]/32768.;
            if (pcm[k] && firstSample<0) firstSample=n*int(WaterSound::Rate)/rate+int(k/2);
            high=std::max(high,std::abs(value));squares+=value*value;
        }
        peak=std::max(peak,high);power+=squares;
        for (const auto& a:f.inputs) {
            pressure+=a.impulseNs;
            if (full) sources<<f.tick<<','<<f.time<<','<<a.region<<','<<a.layer<<','<<labels[int(a.kind)]<<','
                <<a.id<<','<<a.position.x<<','<<a.position.y<<','<<a.position.z<<','<<a.material<<','
                <<a.impulseNs<<','<<a.depthM<<','<<a.speedMps<<','<<a.flowM3s<<','<<a.slope<<','<<a.turbulence
                <<','<<a.fallM<<','<<a.airFraction<<','<<a.fill<<','<<a.watts<<','<<a.occlusion<<'\n';
        }
        if (full) for (const auto& b:v) voices<<f.tick<<','<<b.serial<<','<<labels[int(b.source.kind)]<<','
            <<b.source.id<<','<<b.age<<','<<b.contacts<<','<<b.gain<<','<<b.pitch<<','<<b.pan<<','<<b.cutoffHz
            <<','<<b.releasing<<'\n';
        const SoundInput a=f.inputs.empty()?SoundInput{}:f.inputs.front();
        timeline<<f.tick<<','<<f.time<<','<<f.inputs.size()<<','<<v.size()<<','<<r.started<<','<<r.merged
            <<','<<r.skipped<<','<<r.stolen<<','<<r.underwater<<','<<r.submerged<<','<<f.listener.immersionM
            <<','<<(v.empty()?0:v.front().cutoffHz)<<','<<a.flowM3s<<','<<a.fallM<<','<<a.airFraction<<','<<a.fill
            <<','<<a.material<<','<<a.watts<<','<<pressure<<','<<a.depthM<<','<<a.speedMps<<','<<high
            <<','<<std::sqrt(squares/pcm.size())<<'\n';
    }
    const int latency=firstSample-first*int(WaterSound::Rate)/rate;
    check(peakVoices<=32 && peak<.95 && peak>.02 && latency>=0 && latency<int(WaterSound::Rate)/rate &&
        last<8*rate-1 && timeline.flush() && (!full || (voices.flush() && sources.flush() && audio.flush())),"mix");
    if (mode==Rain) check(total==3001 && total==starts+merged+skipped,"rain counts");
    stats<<names[mode]<<','<<rate<<','<<grid<<','<<total<<','<<starts<<','<<merged<<','<<skipped
         <<','<<stolen<<','<<peakVoices<<','<<first<<','<<last<<','<<latency<<','<<peak<<','
         <<std::sqrt(power/(16*WaterSound::Rate))<<std::endl;
}
}
int main(int argc,char** argv)
{
    if (argc<2 || argc>3 || (argc==3 && std::string(argv[2])!="--ci")) return 1;
    const Path root=argv[1];
    std::filesystem::create_directories(root);
    std::ofstream stats(root/"summary.csv"),track;
    stats<<"case,hz,cells,inputs,starts,merged,skipped,stolen,peak_voices,first_block,last_block,latency_samples,peak,rms\n";
    if (argc==2) {
        track.open(root/"Zvuk.wav",std::ios::binary);
        wave(track,8*SoundLab::Count);
    }
    for (int m=0;m<SoundLab::Count;++m) {
        run(root,m,120,20,argc==2,stats,track);
        if (argc==2) {
            run(root,m,240,20,false,stats,track);
            run(root,m,120,40,false,stats,track);
        }
    }
    return stats.flush() && (argc!=2 || track.flush())?0:1;
}
