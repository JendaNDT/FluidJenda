#include "Tank.h"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace FluidJenda;

// Central XZ plane through the first row on the +Y side of the midpoint.
bool writeSection(const VolumeState& state,const VolumeLab::Tank& tank,
                  std::ostream& csv,std::ostream& svg)
{
    const int n=tank.config.nx;
    const double dx=tank.config.dx, y=(n/2+.5)*dx;
    const double scale=400, side=scale/n;
    csv<<"region,revision,time_s,x_m,y_m,z_m,alpha,beta,pressure_Pa,u_m_s,v_m_s,w_m_s\n"
       <<std::setprecision(17);
    svg<<R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="642" viewBox="0 0 1000 642" role="img" aria-labelledby="title desc">
<title id="title">FluidJenda | Hydrostatika v uzavřené nádrži</title>
<desc id="desc">Analytická počáteční data. Voda do poloviny nádrže, přetlak roste lineárně s hloubkou.</desc>
<style>text{font-family:Segoe UI,Arial,sans-serif;fill:#17334a;font-size:15px}.small{font-size:13px;fill:#446479}.label{font-size:13px;font-weight:bold;letter-spacing:1.6px;fill:#006d71}.number{font-size:20px;font-weight:bold}</style>
<rect width="1000" height="642" fill="#f7fafb"/>
<text x="54" y="40" class="label">FLUIDJENDA   /   V66     ·     D02     /     ANALYTICKÝ POČÁTEČNÍ STAV</text>
<text x="54" y="86" style="font-size:32px;font-weight:600">Tlak pod hladinou</text>
<text x="945" y="83" text-anchor="end" class="small">t = 0 s   ·   ρ = 1 000 kg/m³   ·   g = 9,81 m/s²</text>
<text x="88" y="130" class="label">ŘEZ XZ</text>
<text x="488" y="130" text-anchor="end" class="small">)svg"
       <<n<<" × "<<n<<"   /   y = "<<y<<R"svg( m</text>
<text x="596" y="130" class="label">PŘETLAK V OSE NÁDRŽE</text>
<text x="932" y="130" text-anchor="end" class="small">Pa</text>
<rect x="88" y="154" width="400" height="400" fill="#eaf1f5"/>
)svg";
    const double wall=tank.Reference(0);
    for (int k=0;k<n;++k) {
        for (int i=0;i<n;++i) {
            VolumeProbe p;
            if (!state.Probe({(i+.5)*dx,y,(k+.5)*dx},p)) return false;
            csv<<p.region<<','<<p.revision<<','<<p.time<<','<<p.centre.x<<','<<p.centre.y<<','
               <<p.centre.z<<','<<p.cell.alpha<<','<<p.cell.beta<<','<<p.cell.pressurePa<<','
               <<p.velocity.x<<','<<p.velocity.y<<','<<p.velocity.z<<'\n';
            if (i!=n/2) continue;
            const double level=554-scale*p.centre.z;
            if (p.cell.alpha>0) {
                svg<<"<rect x=\"88\" y=\""<<level-side/2<<"\" width=\"400\" height=\""<<side
                   <<"\" fill=\"hsl(197,75%,"<<74-45*p.cell.pressurePa/wall<<"%)\"/>\n";
            }
            svg<<"<circle cx=\""<<596+316*p.cell.pressurePa/wall<<"\" cy=\""<<level
               <<"\" r=\""<<(n>40 ? 2 : 3.5)<<"\" fill=\"#007b84\"><title>"
               <<p.centre.z<<" m · "<<p.cell.pressurePa<<" Pa</title></circle>\n";
        }
    }
    svg<<"<path fill=\"none\" stroke=\"#17334a\" stroke-opacity=\".13\" d=\"";
    for (int i=1;i<n;++i) svg<<"M"<<88+i*side<<" 154v400M88 "<<154+i*side<<"h400";
    svg<<R"svg("/>
<rect x="88" y="154" width="400" height="400" stroke="#17334a" fill="none" stroke-width="2"/>
<path d="M88 354H488" stroke="#006d71" stroke-width="2"/>
<path d="M488 154H944M488 354H944M488 554H944" stroke="#7993a3" stroke-dasharray="4 5"/>
<path d="M596 154V354L912 554" stroke="#007b84" stroke-width="1.5" fill="none"/>
<g text-anchor="end"><text x="72" y="159">1 m</text><text x="72" y="359">0,5</text><text x="72" y="559">0</text></g>
<text x="288" y="256" text-anchor="middle" class="number">Vzduch</text>
<text x="288" y="455" text-anchor="middle" class="number" style="fill:white">Voda · 500 kg</text>
<text x="623" y="252">0 Pa</text>
<text x="623" y="338">Hladina</text>
<text x="912" y="473" text-anchor="end" class="number">)svg"<<wall<<R"svg( Pa</text>
<text x="912" y="496" text-anchor="end" class="small">na dně</text>
<circle cx="912" cy="554" r="5" fill="#f7fafb" stroke="#007b84" stroke-width="2"/>
<text x="88" y="582" class="small">0</text><text x="488" y="582" text-anchor="end" class="small">1 m</text>
<text x="54" y="617" class="small">Body ukazují hodnoty ve středech buněk. Čára znázorňuje analytický vztah p = ρgh. Rychlost je ve všech buňkách nulová.</text>
</svg>
)svg";
    return true;
}
}

int main(int argc,char** argv)
{
    int n=20;
    if (argc==3) {
        const std::string_view value=argv[2];
        const auto end=value.data()+value.size();
        const auto parsed=std::from_chars(value.data(),end,n);
        if (parsed.ec!=std::errc{} || parsed.ptr!=end) return 2;
    }
    if (argc<2 || argc>3 || (n!=20 && n!=40 && n!=80)) {
        std::cerr<<"Usage: VolumeLab output-directory [20|40|80]\n";
        return 2;
    }
    VolumeLab::Tank tank(n);
    FluidJenda::DomainWorld world;
    if (auto result=tank.Prepare(world); !result) { std::cerr<<result.reason<<"\n"; return 1; }
    const auto state=world.AcquireSnapshot();
    const std::filesystem::path dir(argv[1]);
    std::error_code error;
    std::filesystem::create_directories(dir,error);
    if (error) { std::cerr<<error.message()<<"\n"; return 1; }
    std::ofstream csv(dir/"section.csv"),svg(dir/"section.svg");
    if (!csv || !svg || !writeSection(*state,tank,csv,svg)) return 1;
    csv.close(); svg.close();
    if (!csv || !svg) return 1;
    std::cout<<"D02 initial reference, N="<<n<<" massKg="<<state->Find(1)->MassKg()
             <<" bottomPa="<<tank.Reference(0)<<" fieldBytes="<<world.LiveBytes()<<"\n";
    return 0;
}
