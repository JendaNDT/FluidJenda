#include "Experiment.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace Dip;
void require(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
void near(double actual,double expected,double tolerance=1.e-11)
{
    if (!(std::abs(actual-expected)<=tolerance)) {
        std::cerr<<actual<<" vs "<<expected<<" tolerance "<<tolerance<<'\n';
        std::exit(1);
    }
}
void hydrostatic()
{
    Flow g(2,2,Dx);
    for (auto& c:g.cells) c.water.h=Water;
    const auto volume=g.Volume();
    const VesselGeometry s;
    Immersion v;
    require(v.Attach(g,1,1,s,.24),"attach");
    near(v.Read().weight,1.7658);
    near(v.Read().buoyancy,0);
    for (int i=1;i<=200;++i) {
        const double z=.24-.08*std::min(i/150.,1.);
        require(g.Advance(i*.002) && v.Hold(g,z),"immerse");
        near(g.Volume(),volume);
        near(v.Read().inside,0);
    }
    const double tankArea=4*Dx*Dx;
    // In a rectangular tank a partially immersed empty box raises the level
    // by A_box * (original level - bottom) / (A_tank - A_box).
    const double rise=s.Area()*(Water-.16)/(tankArea-s.Area());
    for (const auto& c:g.cells) near(c.water.h+c.bed,Water+rise);
    near(v.Read().displaced,tankArea*rise);
    near(v.Read().buoyancy,9810*tankArea*rise);
    near(v.Read().grip,v.Read().weight-v.Read().buoyancy);
    require(v.Read().grip<0,"hand must press down");
}
void weir()
{
    Flow g(2,2,Dx);
    VesselGeometry s;
    const double height=s.Height(),z=.06;
    const double dryHead=z+height-s.Area()*height/(4*Dx*Dx);
    for (auto& c:g.cells) c.water={dryHead,.001,.002};
    g.cells[0].water.h+=.015;
    const double initial=g.Volume();
    Immersion v;
    require(v.Attach(g,1,1,s,.32),"attach");
    // Uniform local column test, with the grid clock supplied by the test.
    g.time=.001;
    const auto old=g.cells[0].water;
    require(v.Hold(g,z),"single wet corner");
    const double q=2./3.*s.discharge*s.width*std::sqrt(2*9.81*.015)*.015;
    near(v.Read().inflow,q);
    near(v.Read().inside,q*.001);
    near(v.Read().rimHead,.015);
    near(v.Read().impulseX,1000*q*.001*old.qx/old.h);
    near(v.Read().impulseY,1000*q*.001*old.qy/old.h);
    near(g.cells[0].water.qx/g.cells[0].water.h,old.qx/old.h);
    for (int i=1;i<4;++i) near(g.cells[i].water.h,dryHead);
    near(g.Volume()+v.Read().inside,initial);
    near(g.added,0);near(g.lost,0);
}

double lift(Motion m,bool full)
{
    Experiment d;
    require(d.Begin(m,false),"start");
    double previous=0,peakStage=Water;
    bool partial=false;
    while (d.tank.tick<d.end) {
        require(d.DipStep(),"lift step");
        const auto& v=d.tank.body.Read();
        require(v.inside>=previous && v.inside<=d.tank.body.Geometry().Capacity(),"capacity");
        if (v.inside>previous) require(v.rimHead>0,"flow through dry rim");
        if (v.inside>0 && v.inside<.001299) partial=true;
        near(v.inside-previous,v.inflow/Hz);
        near(d.tank.grid.Volume()+v.inside,d.tank.initial);
        near(d.tank.MeanStage()*Side*Side,d.tank.grid.Volume()+v.displaced);
        peakStage=std::max(peakStage,d.tank.MeanStage());
        previous=v.inside;
    }
    const auto& v=d.tank.body.Read();
    require(peakStage>Water && !d.DipStep(),"stage");
    near(v.buoyancy,0);
    near(v.grip,(.18+v.inside*1000)*9.81);
    if (full) {
        require(partial,"instant fill");
        near(v.inside,.0013);
        near(v.grip,14.5188);
    }
    return previous;
}
void progress()
{
    near(lift({.25,1.4,.6},false),0.);
    lift({.17,1.4,.6},true);
    const double fast=lift({.20,.8,.6},false);
    const double slow=lift({.20,2.4,.6},false);
    require(fast>.0005 && fast<slow && slow<.0013,"residence time");
}
void floating()
{
    for (double load:{0.,.0004,.0013}) {
        Tank tank;
        require(tank.Reset({},load),"start float");
        for (int step=1;step<=12*Hz;++step) {
            require(tank.Next(Motion{.27,1.4,.6}.Rim(double(step)/Hz),step>Hz*1.8),"float");
            if (step>Hz*1.8) near(tank.body.Read().grip,0);
        }
        const auto& v=tank.body.Read();
        near(v.inside,load);
        near(v.support,0);
        near(v.buoyancy,v.weight,.015);
        near(v.velocity,0,.001);
        near(tank.MeanStage()-v.bottom,v.mass/(1000*tank.body.Geometry().Area()),.00015);
    }
    VesselGeometry heavy;
    heavy.dryMass=3.;
    Tank tank;
    require(tank.Reset(heavy),"heavy");
    for (int step=0;step<Hz*3;++step) require(tank.Next(0,true),"sink");
    const auto& v=tank.body.Read();
    near(v.bottom,0);near(v.support,v.weight-v.buoyancy);near(v.grip,0);
    require(v.support>0,"floor");
}
void invalid()
{
    Tank tank;
    auto& grid=tank.grid;
    VesselGeometry s;
    require(tank.Reset(),"initial");
    Immersion bad;
    require(!bad.Attach(grid,0,1,s,.24),"invalid corner");
    require(!bad.Attach(grid,1,1,s,.24,.002),"overfilled");
    s.wall=.12;
    require(!bad.Attach(grid,1,1,s,.24),"unresolved walls");
    s={};s.dryMass=0;
    require(!bad.Attach(grid,1,1,s,.24),"mass");
    auto& v=tank.body;
    require(!v.Hold(grid,.2),"duplicate time");
    require(grid.Advance(.001),"clock");
    const double volume=grid.Volume();
    grid.cells[10].solid=true;
    require(!v.Hold(grid,.03),"solid");
    grid.cells[10].solid=false;
    grid.cells[10].bed=.01;
    require(!v.Hold(grid,.03),"foreign bed change");
    grid.cells[10].bed=0;
    require(!v.Hold(grid,-.001) && !v.Hold(grid,std::numeric_limits<double>::quiet_NaN()),"bad height");
    near(grid.Volume(),volume);near(v.Read().time,0);
    for (const auto& c:grid.cells) near(c.bed,0);
    require(v.Hold(grid,.23),"retry");
    require(grid.Advance(.03) && !v.Release(grid),"step too long");
}
void pourBack()
{
    for (double low:{.20,.17}) {
        Experiment d;
        require(d.Begin({low,1.4,.6},false),"start");
        while (d.tank.tick<d.end) require(d.DipStep(),"dip");
        const double v=d.tank.body.Read().inside;
        ParticleLiquid invalid;
        ParticleSettings settings;
        settings.upper={.1,.1,.1};
        require(!d.tank.body.ToParticles(d.tank.grid,invalid,settings),"outside bounds");
        near(d.tank.body.Read().inside,v);
        require(d.Pour() && !d.Pour(),"handoff once");
        near(d.drops.Volume(),v);near(d.InCup(),v);
        near(d.drops.Time(),d.tank.grid.time);near(d.tank.body.Read().inside,0);
        double air=0;
        for (int k=0;k<3*Hz;++k) {
            require(d.PourStep(),"return");
            near(d.drops.Volume()+d.landed,v);
            near(d.tank.grid.Volume()+d.drops.Volume(),d.tank.initial);
            air=std::max(air,d.drops.Volume()-d.InCup());
        }
        require(air>0 && d.drops.Particles().empty(),"airborne and landed");
        near(d.tank.grid.Volume(),d.tank.initial);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const std::string_view name=argv[1];
    if (name=="Archimedes") hydrostatic();
    else if (name=="Rim") weir();
    else if (name=="Progressive") progress();
    else if (name=="Float") floating();
    else if (name=="Reject") invalid();
    else if (name=="Return") pourBack();
    else return 2;
}
