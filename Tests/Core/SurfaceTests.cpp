#include "Surface.h"
#include <iostream>
#include <cstdlib>

namespace {
using namespace Lab;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr << why << '\n'; std::exit(1);}
}
bool near(double x,double y) { return std::abs(x-y)<1.e-10; }
void ruts()
{
    Ruts road;
    for (auto& track:road.tracks) for (auto& cell:track) cell.compaction=.08;
    require(near(road.Volume(0)+road.Volume(1),.4),"T11 two tracks hold 400 litres");
    require(road.Fill(0,.15) && near(road.Level(0)+.08,.06) && near(road.Level(1)+.08,0),"T21 isolated depths");
    const auto saved=road;
    road.Fill(1,.3);
    require(near(road.overflow,.1),"spill over lip");
    road=saved;
    require(road.water[0]==.15 && road.water[1]==0,"T21 independent restore");
    road.Equalize();
    for (int i=0;i<2;++i)
        require(near(road.water[i],.075) && near(road.Level(i)+.08,.03),"T21 joined depths");
}
void plate()
{
    Ruts road;
    const Footprint wheel{true,4000,.02,.1};
    require(road.Pass(0,0,10,{false,4000,.02,.1},1) && road.revision==0,"T10 airborne wheel");
    require(!road.Pass(0,0,10,{true,4000,0,0},0) && !road.revision,"reject invalid patch");
    require(road.Pass(0,0,10,wheel,0) && road.Pass(1,10,0,wheel,1),"dry and wet passes");
    const double load=road.tracks[0].back().Support();
    road.Unload(0);road.Unload(1);
    require(road.tracks[0].back().Support()>load && road.Volume(1)>road.Volume(0),"elastic rebound and moisture");
    for (int s=0;s<2;++s) {
        for (const auto& c:road.tracks[s]) require(c.Permanent()>0,"no gaps");
        require(near(road.BankVolume(s),road.Volume(s)*.4),"displaced bank");
    }
    const double previous=road.tracks[1][10].Permanent();
    for (int i=0;i<30;++i) require(road.Pass(1,.525,.525,wheel,1),"stationary wheelspin");
    require(near(road.tracks[1][10].Permanent(),.08) && road.tracks[1][10].Permanent()>previous,"bedrock");
}
void thaw()
{
    Snow fresh{30},packed=fresh;
    require(near(fresh.Height(),.2) && packed.Compress(300,0) && near(packed.Height(),.1),"snow load");
    Snow ploughed=packed;
    require(ploughed.Compress(300,.3) && near(ploughed.bank,9),"snow bank");
    for (auto s:{fresh,packed,ploughed}) {
        require(s.Advance(2,1000) && s.Advance(.5,1000) && near(s.liquid,2.5),"thaw hysteresis");
        auto saved=s;
        require(s.Advance(.2,100) && near(s.liquid,2.5) && s.Advance(10,5000) && near(s.liquid,30),"full melt");
        require(saved.Advance(10,5000) && near(saved.liquid,s.liquid),"restore during thaw");
        require(s.Advance(-2,20000) && near(s.ice,30) && near(s.Total(),30),"ice balance");
    }
    const auto oil=BodyForces(.5,.4,0,-2,FluidJenda::FluidMaterial::Oil());
    require(near(oil.buoyancy,4414.5) && near(oil.dragY,-720.),"oil buoyancy and drag");
    const auto left=BodyForces(.5,.4,0,-2),right=BodyForces(.5,.4,0,2);
    require(near(left.buoyancy,4905) && near(left.dragY,-right.dragY) && left.dragY<0 &&
            BodyForces(.5,.4,0,0).dragY==0,"buoyancy and relative drag");
}
}
int main() {ruts();plate();thaw();}
