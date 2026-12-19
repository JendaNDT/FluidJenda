#pragma once

namespace FluidJenda {

struct Point3 {
    double x=0, y=0, z=0;
    Point3 operator+(Point3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Point3 operator-(Point3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Point3 operator*(double k) const { return {k*x,k*y,k*z}; }
    double SquaredLength() const { return x*x+y*y+z*z; }
};

}
