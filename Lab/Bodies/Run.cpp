#include "FluidJenda/BodyTank.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string_view>
namespace {
using namespace FluidJenda;

void check(bool ok,const char* why)
{
    if (!ok) {std::cerr<<why<<'\n';std::exit(1);}
}
double gauge(const BodyTank& tank,double x,double y)
{
    WaveSample s;
    check(tank.Waves().Sample(x,y,s),"wave sample");
    return s.elevation;
}
void obstacle(std::ostream& out)
{
    // Momentum balance on the complete channel. Subtract both outer-wall
    // impulses, leaving the force exerted by the stream on a fixed bed step.
    out<<"height_m,time_s,volume_m3,through_m3,stone_Ns\n";
    for (double height:{0.,.04}) {
        Flow g(100,20,.01);
        g.section=50;
        for (auto& cell:g.cells) cell.water.h=.08;
        std::vector<BedEdit> rock;
        for (int j=7;j<13;++j) for (int i=47;i<53;++i)
            rock.push_back({std::size_t(j*100+i),height});
        check(SetSubmergedBed(g,rock,.12) && std::abs(g.Volume()-.016)<1.e-12,"equal fill");
        for (auto& cell:g.cells) cell.water.qx=cell.water.h*.22;
        const double initial=g.Volume();
        const auto momentum=[&]() {
            double q=0;
            for (const auto& c:g.cells) q+=c.water.qx;
            return 1000*g.dx*g.dx*q;
        };
        const double first=momentum();
        double edge=0;
        while (g.time<.20) {
            double force=0;
            for (int j=0;j<20;++j) {
                const double a=g.cells[100*j].water.h,b=g.cells[100*j+99].water.h;
                force+=1000*g.dx*4.905*(a*a-b*b);
            }
            check(g.Step(.20),"obstacle");
            edge+=force*g.lastDt;
            check(std::abs(g.Volume()-initial)<1.e-12,"channel water");
            out<<height<<','<<g.time<<','<<g.Volume()<<','<<g.crossed<<','<<first+edge-momentum()<<'\n';
        }
        check(height?first+edge-momentum()>1.e-5:std::abs(first+edge-momentum())<1.e-10,"stone reaction");
    }
}
void moments(std::ostream& out)
{
    out<<"angle_rad,volume_m3,lift_N,roll_Nm,pitch_Nm,yaw_Nm,work_W\n";
    SurfaceWaves field;
    check(field.Reset({.9,.6,.12}),"flat");
    for (int j=-10;j<=10;++j) {
        FreeReading pose;pose.centre={.45,.3,.12};
        pose.rotation=VesselRotation::Vector({.01*j,0,0});
        HullLoad r;
        check(SampleHull(field,.12,pose,{.1,.08,.04},1,r) && j*r.torque.x<=0,"righting moment");
        out<<.01*j<<','<<r.volume<<','<<r.force.z<<','<<r.torque.x<<','<<r.torque.y<<','<<r.torque.z<<','<<r.workRate<<'\n';
    }
}
void freeMotion(std::ostream& out)
{
    // Particle boundary only. No added buoyancy from SampleHull.
    ParticleSettings s;s.gravity={};s.spacing=.015;
    ParticleLiquid fluid;
    FreeVessel body;
    const VesselGeometry shape{.12,.075,.015,.015,.75};
    const auto rot=VesselRotation::Vector({.3,.4,.5});
    check(body.Start(shape,{.5,.5,.5},rot),"free start");
    const auto point=body.World({.035,.02,-shape.depth+.0073});
    check(fluid.Reset(s,{{point,rot.Rotate({0,0,-1})}}),"particle");
    out<<"time_s,x_m,y_m,z_m,qw,qx,qy,qz,Fx_N,Fy_N,Fz_N,Tx_Nm,Ty_Nm,Tz_Nm\n";
    for (int n=0;n<200;++n) {
        check(body.Step(fluid,.002),"free motion");
        const auto& r=body.Read();
        const auto p=r.centre,f=r.waterImpulse*500,m=r.waterAngularImpulse*500;
        const auto q=r.rotation;
        out<<fluid.Time()<<','<<p.x<<','<<p.y<<','<<p.z<<','<<q.w<<','<<q.x<<','<<q.y<<','<<q.z<<','
           <<f.x<<','<<f.y<<','<<f.z<<','<<m.x<<','<<m.y<<','<<m.z<<'\n';
    }
    check(body.Read().angularMomentum.SquaredLength()>0,"torque");
}
}
int main(int argc,char** argv)
{
    if (argc<2 || argc>3) return 1;
    const std::string_view variant=argc==3?argv[2]:"";
    if (!variant.empty() && variant!="--half" && variant!="--fine") return 1;
    const int rate=variant=="--half"?1200:600;
    const double dt=1./rate;
    const std::filesystem::path dir(argv[1]);
    std::filesystem::create_directories(dir);
    std::ofstream rows(dir/"bodies.csv"),fields(dir/"bodies.bin",std::ios::binary),
        stats(dir/"summary.csv"),channel(dir/"channel.csv"),loads(dir/"moments.csv"),
        free(dir/"free.csv"),energy(dir/"energy.csv");
    for (auto out:{&rows,&stats,&channel,&loads,&free,&energy}) *out<<std::setprecision(16);
    obstacle(channel);moments(loads);freeMotion(free);
    rows<<"scene,frame,time_s,depth_m,mean_m,volume_ml,body_m,z_m,v_m_s,hull_m,speed_m_s,lift_N,drag_N,bow_m,wake_m,box_m,waves_J,motor_J,total_J,loss_J\n";
    energy<<"scene,time_s,energy_J,viscous_J,contact_J,bed_J,drive_J,bed_Ns,residual_J,impulse_error_Ns\n";
    stats<<"scene,speed_m_s,depth_m,z_range_m,bow_peak_m,wake_peak_m,work_J,final_speed_m_s,peak_wave_J,max_error_J,level_rise_m\n";
    // 0..5 player, 6 idle tow, 7 disabled, 8..9 matched v58 pulse,
    // 10 slow shallow. Peak measurements use the full physics rate.
    for (int k=0;k<=10;++k) {
        TankSetup c;
        c.sphere=k==1;c.hull=(k>=2 && k<=6)||k==10;
        if (c.sphere) {c.offset=.045;c.damper=.30;}
        if (c.hull) {
            c.offset=0;c.y=.39;
            c.hullSpeed=k==6?0:(k==3||k==10?.30:(k==4?-.55:.55));
            if (k==4) c.hullX=.74;
            if (k==5 || k==10) c.pool.depth=.075;
        }
        const int detail=variant=="--fine"?2:1;
        c.pool.modesX*=detail;c.pool.modesY*=detail;
        SurfaceWaves pulse;
        if (k==8 || k==9) {
            c.offset=0;c.x=.535;c.y=.305;c.pool.modesX=48*detail;c.pool.modesY=32*detail;
            check(pulse.Reset(c.pool) && pulse.Impact(.275,.305,.02,.00197835),"v58 pulse");
        }
        c.feedback=k!=7 && k!=8;
        BodyTank tank;
        check(tank.Start(c,pulse.Ready()?&pulse:nullptr),"start");
        const double first=tank.Read().totalJ;
        const double centre=c.sphere?c.pool.depth:tank.Read().z-c.offset;
        double low=tank.Read().z,high=low,bowPeak=0,wakePeak=0,peak=0,error=0;
        for (int n=0;n<=2*rate;++n) {
            if (n && !tank.Step(dt,c.hull && n<=rate*3/5)) {
                std::cerr<<"scene "<<k<<" refused at "<<n<<'\n';return 1;
            }
            const auto& r=tank.Read();
            low=std::min(low,r.z);high=std::max(high,r.z);peak=std::max(peak,r.waveJ);
            const double sign=c.hullSpeed<0?-1.:1.;
            const double bow=c.hull?gauge(tank,r.hullX+.078*sign,c.hullY):gauge(tank,.25,.3);
            const double wake=c.hull?gauge(tank,r.hullX-.078*sign,c.hullY):gauge(tank,.65,.3);
            bowPeak=std::max(bowPeak,std::abs(bow));wakePeak=std::max(wakePeak,std::abs(wake));
            const double losses=r.viscousJ+r.contactJ+r.bedLossJ;
            error=std::max(error,std::abs(r.totalJ+losses-first-r.driveWork));
            if (c.feedback) check(error<1.e-9,"energy");
            energy<<k<<','<<r.time<<','<<r.totalJ<<','<<r.viscousJ<<','<<r.contactJ<<','<<r.bedLossJ<<','
                  <<r.driveWork<<','<<r.bedImpulse<<','<<r.workError<<','<<r.impulseError<<'\n';
            if (k>=6 || n%(rate/60)) continue;
            rows<<k<<','<<n/(rate/60)<<','<<r.time<<','<<c.pool.depth<<','<<r.level-c.pool.depth<<','<<r.displaced*1.e6
                <<','<<r.z-centre<<','<<r.z<<','<<r.v<<','<<r.hullX<<','<<r.hullSpeed<<','<<r.verticalForce
                <<','<<r.dragX<<','<<bow<<','<<wake<<','<<gauge(tank,c.x,c.y)<<','<<r.waveJ<<','<<r.driveWork
                <<','<<r.totalJ<<','<<losses<<'\n';
            std::vector<double> heights;
            check(tank.Waves().Heights(96,64,heights),"map");
            for (double v:heights) {
                const float f=static_cast<float>(v);
                fields.write(reinterpret_cast<const char*>(&f),sizeof(f));
            }
        }
        const auto& r=tank.Read();
        stats<<k<<','<<(c.hull?c.hullSpeed:0)<<','<<c.pool.depth<<','<<high-low<<','<<bowPeak<<','<<wakePeak
             <<','<<r.driveWork<<','<<r.hullSpeed<<','<<peak<<','<<error<<','<<r.level-c.pool.depth<<std::endl;
    }
    check(rows.flush() && fields.flush() && stats.flush() && channel.flush() && loads.flush() &&
          free.flush() && energy.flush(),"output");
}
