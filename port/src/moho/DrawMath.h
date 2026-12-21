#pragma once
#include "gpg/Geometry.h"
#include <cmath>

namespace Moho::draw {

struct Point2 {
    float x,y;
    double Dot(Point2 b) const { return double(x)*b.x+double(y)*b.y; }          // 0x730170
    Point2 operator-(Point2 b) const { return {x-b.x,y-b.y}; }                  // 0x459990
};

inline double Floor(float x) { return std::floor(double(x)); }                  // 0x459230
inline double Ceil(float x) { return std::ceil(double(x)); }                    // 0x45de40
inline double Sqrt(float x) { return std::sqrt(double(x)); }                    // 0x4599c0
long double Sine(long double);                                                 // 0x459950
long double Cosine(long double);                                               // 0x459960

gpg::Matrix3 Matrix(bool zero);                                                 // 0x459310
gpg::Vector3 Cross(gpg::Vector3 a,gpg::Vector3 b);                              // 0x4595f0
double Dot(gpg::Vector3 a,gpg::Vector3 b);                                      // 0x4596c0
double Length(gpg::Vector3);                                                   // 0x4599d0
gpg::Vector3 Unit(gpg::Vector3);                                               // 0x459710
double Normalize(gpg::Vector3&);                                               // 0x459a10

bool LimitMagnitude(gpg::Vector3&,float max);                                 // 0x725d00

inline float DistanceSq(gpg::Vector3 a,gpg::Vector3 b) {                    // 0x50dec0
    auto d=a-b;
    return d.x*d.x+d.z*d.z+d.y*d.y;
}

// These routines store the scalar first and assume a unit rotation when
// converting to a matrix. gpg::Quaternion uses a different component order.
struct Rotation {
    float w,x,y,z;
    static Rotation Load(const Rotation&);                                     // 0x459800
    static Rotation Between(gpg::Vector3 from,gpg::Vector3 to,
                            gpg::Vector3 oppositeAxis);                         // 0x459820
    gpg::Matrix3 ToMatrix() const;                                              // 0x4593a0
    gpg::Vector3 Rotate(gpg::Vector3) const;                                    // 0x459540
};

} // namespace Moho::draw
