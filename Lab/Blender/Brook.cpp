// Laboratory pulse in a sealed 4 x 2 m reach. Only the bed and the initial
// condition are prescribed. The free surface is computed by the plugin.
#include "FluidJenda/Flow.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
constexpr int NX=160, NY=80, FPS=24, Last=48;
constexpr double Dx=4./NX;
constexpr double StepX=-.85, Left=.46, Right=.165;

double bed(double x, double y)
{
    const double edge=std::abs(y-.044*std::sin(3*x))-.61-.035*std::sin(5*x+y);
    const double bank=.64*std::pow(std::clamp(edge/.34,0.,1.),1.48);
    const double u=(x+.05+.19*y)/.402, v=(y-.07)/.32;
    const double r=std::hypot(u,v), a=std::atan2(v,u);
    const double q=r*(1.+.055*std::sin(3*a+.3)+.038*std::cos(5*a));
    const double rock=.605*std::pow(std::max(0.,1.-q*q),.43)
                    *(1.+.07*u-.045*v+.021*std::sin(x*21+y*16));
    const double ripple=.008*std::sin(7*x+5*y)*std::cos(15*y)+.005*std::sin(17*x+12*y);
    return std::max(rock,bank+.018+ripple);
}

int run(const std::filesystem::path& out)
{
    FluidJenda::Flow f(NX,NY,Dx);
    f.roughness=.022;
    f.dry=1.e-6;
    for (int j=0;j<NY;++j) for (int i=0;i<NX;++i) {
        const double x=Dx*(i+.5)-2, y=Dx*(j+.5)-1;
        auto& c=f.cells[j*NX+i];
        c.bed=bed(x,y);
        c.water.h=std::max(0.,(x<StepX?Left:Right)-c.bed);
    }
    const auto sample=[&](double x,double y){
        const auto& c=f.cells[static_cast<int>((y+1)/Dx)*NX+static_cast<int>((x+2)/Dx)];
        return c.bed+c.water.h;
    };
    const double start=f.Volume();
    if (!(start>1 && start<2 && sample(0,0)>.55)) throw std::runtime_error("invalid reach");
    std::ofstream field, log;
    if (!out.empty()) {
        std::filesystem::create_directories(out);
        field.exceptions(std::ios::failbit|std::ios::badbit);
        log.exceptions(std::ios::failbit|std::ios::badbit);
        field.open(out/"brook.txt");
        log.open(out/"balance.csv");
        field<<NX<<' '<<NY<<' '<<FPS<<' '<<Last+1<<' '<<StepX<<' '<<Left<<' '<<Right<<'\n';
        field<<std::setprecision(9);
        for (const auto& c:f.cells) field<<c.bed<<' ';
        field<<'\n';
        log<<"frame,time_s,volume_m3,residual_m3,inlet_z_m,side_z_m,exit_z_m\n"<<std::setprecision(15);
    }
    double residual=0, peak=0;
    for (int k=0;k<=Last;++k) {
        const double target=static_cast<double>(k)/FPS;
        if (k && !f.Advance(target)) throw std::runtime_error("rejected step");
        for (const auto& c:f.cells) {
            if (!(c.water.h>=0 && std::isfinite(c.water.h))) throw std::runtime_error("invalid depth");
            if (!out.empty()) field<<c.water.h<<' ';
        }
        const double d=f.Volume()-start;
        if (std::abs(f.time-target)>1.e-10 || std::abs(d)>1.e-9 || !std::isfinite(d))
            throw std::runtime_error("closed reach conservation");
        residual=std::max(residual,std::abs(d));
        peak=std::max(peak,sample(.675,0));
        if (!out.empty()) {
            field<<'\n';
            log<<k+1<<','<<f.time<<','<<f.Volume()<<','<<d<<','<<sample(-.5,0)<<','
               <<sample(0,-.4)<<','<<sample(.675,0)<<'\n';
        }
    }
    if (!out.empty()) { field.close(); log.close(); }
    if (peak<Right+.04) throw std::runtime_error("pulse did not pass the rock");
    std::cout<<std::setprecision(10)<<"Initial m3 "<<start<<", max residual m3 "<<residual
             <<", downstream peak m "<<peak<<'\n';
    return 0;
}
}

int main(int argc,char** argv)
{
    try { return run(argc>1 ? std::filesystem::path(argv[1]) : std::filesystem::path()); }
    catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
