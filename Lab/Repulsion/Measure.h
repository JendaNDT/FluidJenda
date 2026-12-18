#pragma once
#include "../Free/Tank.h"
#include "FluidJenda/OpenVessel.h"

namespace Probe {
using namespace Basin;
constexpr VesselGeometry shape{.12,.075,.015,.015,1.6};
constexpr auto edge=OpenVessel::Rim::Flush;
constexpr auto outside=OpenVessel::Exterior::HalfKernel;
constexpr double unit=3.375; // ml at 15 mm

// A level, prescribed vessel only. Measure hard contact corrections before
// conversion to N s. Keep the rounded outer edge separate from the flat base.
struct Gauge final : ParticleBoundary {
    OpenVessel cup;
    mutable double flat=0,corner=0,side=0;
    bool Project(Point3& p,double r) const override {
        const auto start=p;
        if (!cup.Project(p,r)) return false;
        const auto delta=start-p;
        if (delta.SquaredLength()==0) return true;
        const auto q=cup.Local(p);
        if (q.z<-shape.Height() && std::max(std::abs(q.x),std::abs(q.y))<=.075)
            flat+=delta.z;
        else if (q.z<-shape.Height()) corner+=delta.z;
        else side+=delta.z;
        return true;
    }
    WallSample SupportAt(Point3 p,double d) const override { return cup.SupportAt(p,d); }
};

// Every accepted substep, including a change of pose. The cavity flag may
// change only via the lip. Also check the projected distance to solid material.
struct Guard {
    std::vector<unsigned char> previous;
    bool check(const ParticleLiquid& water,const OpenVessel& cup) {
        const auto& particles=water.Particles();
        if (previous.empty()) previous.resize(particles.size(),2);
        if (particles.size()!=previous.size()) return false;
        for (std::size_t i=0;i<particles.size();++i) {
            const auto p=particles[i].position;
            auto projected=p;
            if (!cup.Project(projected,water.ContactRadius()) ||
                (p-projected).SquaredLength()>1.e-18) return false;
            // A centre projected to the flush lip can round a few ulps
            // below zero when transformed back into tilted local space.
            const int zone=cup.Local(p).z>=-1.e-9 ? 2 : int(cup.Contains(p));
            if (zone+previous[i]==1) return false;
            previous[i]=static_cast<unsigned char>(zone);
        }
        return true;
    }
};

// Independent 60 Hz sample of actual positions after projection. Use the
// bare fluid kernel (no images or wall contribution) for a crowding indicator.
struct Sample {
    double closest=ParticleLiquid::Support,peak=0,rms=0;
    int bath=0,feed=0,below=0;
    Sample(const ParticleLiquid& water,const OpenVessel& cup,std::size_t tank) {
        constexpr double h=ParticleLiquid::Support;
        const double d=water.Spacing(),scale=1/(h*d);
        const auto& a=water.Particles();
        const int nx=int(.33*scale)+1,ny=int(.27*scale)+1,nz=int(.36*scale)+1;
        std::vector<int> head(nx*ny*nz,-1),link(a.size());
        std::vector<double> rho(a.size(),1.);
        double min2=1;
        for (int i=0;i<int(a.size());++i) {
            const auto p=a[i].position,q=cup.Local(p);
            if (cup.Contains(p)) ++(std::size_t(i)<tank?bath:feed);
            if (q.z<=-shape.Height() && std::max(std::abs(q.x),std::abs(q.y))<.075) ++below;
            rms+=a[i].velocity.SquaredLength();
            const auto g=p*scale;
            const int x=int(g.x),y=int(g.y),z=int(g.z);
            for (int k=std::max(0,z-1);k<=std::min(nz-1,z+1);++k)
            for (int r=std::max(0,y-1);r<=std::min(ny-1,y+1);++r)
            for (int col=std::max(0,x-1);col<=std::min(nx-1,x+1);++col)
            for (int j=head[(k*ny+r)*nx+col];j>=0;j=link[j]) {
                const double r2=(p-a[j].position).SquaredLength()*scale*scale;
                if (r2>=1) continue;
                min2=std::min(min2,r2);
                const double t=1-r2,w=t*t*t;
                rho[i]+=w;rho[j]+=w;
            }
            const int cell=(z*ny+y)*nx+x;
            link[i]=head[cell];head[cell]=i;
        }
        const auto w=[h](double r2){const double u=1.-r2/(h*h);return u*u*u;};
        peak=*std::max_element(rho.begin(),rho.end())/(1+6*w(1)+12*w(2)+8*w(3));
        closest=std::sqrt(min2)*h*d*1000;
        rms=std::sqrt(rms/a.size())*1000;
    }
};
}
