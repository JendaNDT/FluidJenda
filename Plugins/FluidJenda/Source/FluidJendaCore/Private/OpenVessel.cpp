#include "FluidJenda/OpenVessel.h"
#include <algorithm>
#include <cmath>

namespace FluidJenda {
bool OpenVessel::Set(VesselGeometry g, Point3 origin, double radians, Rim edge, Exterior outside)
{
    if (!(g.width>0 && g.depth>0 && g.wall>0 && g.base>0) ||
        !std::isfinite(g.width+g.depth+g.wall+g.base) || !(g.Capacity()>0) ||
        !std::isfinite(g.Capacity()) || !std::isfinite(g.Area()) ||
        (outside!=Exterior::Kernel && outside!=Exterior::Contact && outside!=Exterior::HalfKernel) ||
        (edge!=Rim::Sphere && edge!=Rim::Flush && edge!=Rim::FlushPressure) ||
        !std::isfinite(origin.SquaredLength()) || !std::isfinite(radians)) return false;
    shape=g;
    centre=origin;
    SetMotion(origin,{},0);
    rim=edge;
    exterior=outside;
    c=std::cos(radians);
    s=std::sin(radians);
    return true;
}
ViscousWall OpenVessel::ShearAt(Point3 p,double) const
{
    const auto q=Local(p);
    const double a=.5*shape.width,b=a+shape.wall;
    Point3 normal;
    double gap;
    if (Contains(p)) {
        const double x=a-std::abs(q.x),y=a-std::abs(q.y);
        gap=shape.depth+q.z;
        normal={0,0,1};
        if (x<gap) {gap=x;normal={1,0,0};}
        if (y<gap) {gap=y;normal={0,1,0};}
    } else {
        // Exterior of the box and the two nearest rim segments. Above
        // the opening the closest point cannot lie in the empty plane.
        Point3 surface{std::clamp(q.x,-b,b),std::clamp(q.y,-b,b),
                       std::clamp(q.z,-shape.Height(),0.)};
        if (q.z>=0 && std::abs(q.x)<a && std::abs(q.y)<a) {
            if (std::abs(q.x)>std::abs(q.y)) surface.x=std::copysign(a,q.x);
            else surface.y=std::copysign(a,q.y);
        }
        const auto delta=q-surface;
        gap=std::sqrt(delta.SquaredLength());
        if (gap<1.e-12) return {};
        normal=delta*(1./gap);
    }
    const auto r=p-pivot;
    return {Rotate(normal),linear+Point3{omega*r.z,0,-omega*r.x},gap};
}
Point3 OpenVessel::Local(Point3 p) const
{
    const auto d=p-centre;
    return {d.x*c-d.z*s,d.y,d.x*s+d.z*c};
}
Point3 OpenVessel::Rotate(Point3 q) const
{
    return {q.x*c+q.z*s,q.y,q.z*c-q.x*s};
}
Point3 OpenVessel::World(Point3 q) const { return centre+Rotate(q); }
bool OpenVessel::Contains(Point3 p) const
{
    const auto q=Local(p);
    return std::abs(q.x)<=.5*shape.width && std::abs(q.y)<=.5*shape.width &&
        q.z>=-shape.depth && q.z<0;
}
namespace {
double boxBelow(double relativeZ,double width,double depth,double s,double c)
{
    // Height above the lowest corner is the sum of two independent uniform
    // coordinates on a rectangular section. Integrate their trapezoidal PDF.
    const double dx=std::abs(s)*width,dz=std::abs(c)*depth;
    const double a=std::min(dx,dz),b=std::max(dx,dz);
    const double h=relativeZ+.5*dx+std::max(0.,c*depth);
    if (h<=0) return 0;
    if (h>=a+b) return width*width*depth;
    const double y=std::min(h,a+b-h);
    const double fraction=y<a ? .5*(y/a)*(y/b) : (y-.5*a)/b;
    return width*width*depth*(h<.5*(a+b)?fraction:1.-fraction);
}
}
double OpenVessel::VolumeBelow(double worldZ) const
{
    return boxBelow(worldZ-centre.z,shape.width,shape.depth,s,c);
}
double OpenVessel::EnvelopeBelow(double worldZ) const
{
    return boxBelow(worldZ-centre.z,shape.width+2*shape.wall,shape.Height(),s,c);
}
double OpenVessel::RetentionLimit() const
{
    if (c<=1.e-15) return 0;
    const double drop=std::abs(s)*shape.width/c;
    const double depth=drop<=shape.depth ? shape.depth-.5*drop : .5*shape.depth*(shape.depth/drop);
    return shape.width*shape.width*depth;
}
bool OpenVessel::Project(Point3& p,double r) const
{
    if (!(r>0 && r*2<shape.width && r<shape.depth) || !std::isfinite(p.SquaredLength())) return false;
    auto q=Local(p);
    if (rim!=Rim::Sphere && shape.depth<=2*r) return false;
    // Keep the side and bottom clearance unchanged. Recess just the
    // rounded cap by the radius so the top of its exclusion zone is z=0.
    const double top=rim==Rim::Sphere?0.:-r;
    const double inner=.5*shape.width-r,outer=.5*shape.width+shape.wall+r;
    const double floor=-shape.depth+r,base=-shape.Height()-r;
    const double x=std::abs(q.x),y=std::abs(q.y);
    if (x>=outer || y>=outer || q.z>=top+r || q.z<=base ||
        (x<=inner && y<=inner && q.z>=floor)) return true;
    // A spherical centre constraint rounds the *outside* edges. Expanding
    // a tilted box independently on each axis would overstate the contact
    // distance at corners and can jam a gap wider than a particle.
    const double a=.5*shape.width,b=a+shape.wall;
    if (x>b || y>b || q.z< -shape.Height() || q.z>top) {
        bool moved=false;
        const auto repel=[&](Point3 nearest) {
            const Point3 delta=q-nearest;
            const double n2=delta.SquaredLength();
            if (n2>0 && n2<r*r) {q=nearest+delta*(r/std::sqrt(n2)); moved=true;}
        };
        if (q.z>top && x<a && y<a) {
            // The two lips bordering a concave corner. The first projection
            // only increases the clearance to the orthogonal lip.
            repel({std::copysign(a,q.x),q.y,top});
            repel({q.x,std::copysign(a,q.y),top});
        } else {
            repel({std::clamp(q.x,-b,b),std::clamp(q.y,-b,b),std::clamp(q.z,-shape.Height(),top)});
        }
        if (moved) p=World(q);
        return true;
    }
    // A trial centre already in solid material must leave by the nearest
    // admissible face. Substeps must keep wall and particle travel small.
    Point3 best{std::clamp(q.x,-inner,inner),std::clamp(q.y,-inner,inner),std::max(q.z,floor)};
    const auto test=[&](Point3 a){
        if ((q-a).SquaredLength()<(q-best).SquaredLength()) best=a;
    };
    test({std::copysign(outer,q.x),q.y,q.z});
    test({q.x,std::copysign(outer,q.y),q.z});
    test({q.x,q.y,top+r});
    test({q.x,q.y,base});
    p=World(best);
    return true;
}
WallSample OpenVessel::SupportAt(Point3 p,double spacing) const
{
    constexpr double h=ParticleLiquid::Support;
    const auto q=Local(p);
    const double a=.5*shape.width,b=a+shape.wall,reach=h*spacing;
    const double top=rim==Rim::FlushPressure?-.48*spacing:0.;
    const double x=std::abs(q.x),y=std::abs(q.y);
    if (x>b+reach || y>b+reach || q.z>top+reach || q.z< -shape.Height()-reach) return {};
    WallSample sample;
    // Integral of Poly6 over the missing half space. Its derivative is
    // the integral over the circular cross-section at the wall.
    const auto add=[&](Point3 away) {
        const double r2=away.SquaredLength();
        if (r2>=reach*reach || r2==0) return;
        const double d=std::sqrt(r2),t=d/reach;
        const double u=1-t*t, v=1-t;
        constexpr double scale=3.141592653589793*h*h*.25;
        sample.density+=scale*h*v*v*v*v*v*(128+t*(325+t*(345+t*(175+t*35))))/315.;
        sample.push=sample.push+away*(scale*u*u*u*u/d);
    };
    if (x<=a && y<=a && q.z>=-shape.depth) {
        add({q.x-std::copysign(a,q.x),0,std::max(0.,q.z-top)});
        add({0,q.y-std::copysign(a,q.y),std::max(0.,q.z-top)});
        // Narrow vessels may have both parallel walls within kernel range.
        if (a<reach) {
            add({q.x+std::copysign(a,q.x),0,std::max(0.,q.z-top)});
            add({0,q.y+std::copysign(a,q.y),std::max(0.,q.z-top)});
        }
        add({0,0,q.z+shape.depth});
    } else if (exterior!=Exterior::Contact) {
        add(q-Point3{std::clamp(q.x,-b,b),std::clamp(q.y,-b,b),std::clamp(q.z,-shape.Height(),top)});
        if (exterior==Exterior::HalfKernel) {
            sample.density*=.5;
            sample.push=sample.push*.5;
        }
    }
    sample.push=Rotate(sample.push);
    return sample;
}
}
