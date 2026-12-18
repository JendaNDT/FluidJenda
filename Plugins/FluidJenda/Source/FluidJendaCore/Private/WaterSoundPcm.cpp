#include "FluidJenda/WaterSound.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
namespace {
constexpr double tau=6.283185307179586;
double ramp(double x) {return std::clamp(x,0.,1.);}
}

// Excite short, rising bubble resonances above three bands of turbulent noise.
// Each generator owns its random stream, independent of voice ordering and FPS.
double WaterSound::Generator::Next(const SoundVoice& v)
{
    const auto random=[&](){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return double(seed)/4294967296.;
    };
    const double n=random()*2-1;
    low+=.33*(n-low);
    slow+=.048*(low-slow);
    rumble+=.011*(slow-rumble);
    const double spray=low-slow,body=slow-rumble;
    const auto& s=v.source;
    double sound=0,rate=0,base=0,bubbles=0;
    switch (s.kind) {
    case SoundKind::Drop: {
        const double jitter=.73+.64*double((serial*2654435761ULL)%65536)/65536.;
        const double f=680*v.pitch*jitter;
        const double t=std::max(0.,age-.006);
        const double plink=std::sin(tau*f*(t+3.1*t*t))*ramp(t*1200)*std::exp(-t*82);
        sound=(.38*plink+1.05*spray*std::exp(-age*190)+.7*body*std::exp(-age*58))/
            std::sqrt(double(v.contacts));
        break;
    }
    case SoundKind::Foot:
        sound=(3.2*body+.85*spray)*std::exp(-age*14)+
            2.8*rumble*std::exp(-age*22)+.38*spray*std::exp(-std::abs(age-.085)*34);
        rate=125*std::exp(-age*13);base=370;bubbles=.28;break;
    case SoundKind::Brook:
        sound=(.24*spray+1.2*body+.65*rumble)*(1+.15*std::sin(age*8)+.12*std::sin(age*19));
        rate=75+115*s.turbulence;base=425;bubbles=.27;break;
    case SoundKind::Fall:
        sound=2.6*rumble+1.15*body+(.29+.47*s.airFraction)*spray+.07*s.airFraction*n;
        rate=75;base=210;bubbles=.105;break;
    case SoundKind::Pour: {
        const double thickness=s.material==3?.13:s.material==2?.5:1.;
        sound=.76*body+thickness*.37*spray+(.8-thickness*.4)*rumble;
        rate=19+140*thickness;base=530;bubbles=.31;break;
    }
    case SoundKind::Boil:
        sound=.38*body+.18*spray+.38*rumble;
        rate=115;base=260;bubbles=.33;break;
    }
    if (rate>0 && random()*WaterSound::Rate<rate) {
        frequency=std::min(8500.,base*v.pitch*(.55+random()*1.8));
        ring=(.35+.65*random())*bubbles;
        phase=0;chirp=0;
    }
    if (ring>1.e-6) {
        phase+=tau*frequency*(1+chirp*10)/WaterSound::Rate;
        sound+=ring*std::sin(phase)*ramp(chirp*900);
        ring*=.99765;chirp+=1./WaterSound::Rate;
    }
    age+=1./WaterSound::Rate;
    lowpass+=(1-std::exp(-tau*v.cutoffHz/WaterSound::Rate))*(sound-lowpass);
    const double tail=v.duration>0?ramp((v.duration-age)*125):1;
    return lowpass*tail*ramp(age*1800);
}

bool WaterSound::Render(std::vector<std::int16_t>& pcm)
{
    if (!samples) return false;
    std::vector<Generator> next;
    next.reserve(voices.size());
    std::vector<double> stereo(2*samples,0.);
    for (const auto& v:voices) {
        const auto old=std::find_if(generators.begin(),generators.end(),[&](const auto& g){return g.serial==v.serial;});
        Generator g;
        if (old!=generators.end()) g=*old;
        else {
            g.serial=v.serial;
            g.seed=std::uint32_t(v.serial*2654435761ULL+v.source.id*97)|1u;
            g.gain=v.duration>0?v.gain:0;g.pan=v.pan;
        }
        const double step=(v.gain-g.gain)/samples,panStep=(v.pan-g.pan)/samples;
        for (unsigned j=0;j<samples;++j) {
            g.gain+=step;g.pan+=panStep;
            const double a=g.Next(v)*g.gain;
            const double pan=std::clamp(g.pan,-1.,1.);
            stereo[2*j]+=a*std::sqrt(.5-.5*pan);
            stereo[2*j+1]+=a*std::sqrt(.5+.5*pan);
        }
        next.push_back(g);
    }
    generators.swap(next);
    pcm.resize(stereo.size());
    for (std::size_t j=0;j<pcm.size();++j)
        pcm[j]=std::int16_t(std::lround(30000*std::tanh(1.45*stereo[j])));
    samples=0;
    return true;
}
}
