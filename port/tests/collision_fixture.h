#pragma once
#include <cmath>
#include "../include/gpg/Collision.h"
#include "float_fixture.h"
namespace fixture {
using namespace gpg;
inline Vector3 Normal(Triangle tri) {
    Vector3 u = tri.b-tri.a, v = tri.c-tri.a;
    return {u.y*v.z-u.z*v.y, u.z*v.x-u.x*v.z, u.x*v.y-u.y*v.x};
}
inline Matrix3 Rotation(floats::Random& r) {
    // Literal pairs give the two architectures identical inputs even at small angles.
    static const float cs[][2] = {{1,0},{0,1},{-1,0},{0,-1},{.6f,.8f},{.8f,-.6f},
                                  {1,1.e-7f},{.70710678f,.70710678f}};
    auto pair = cs[r.Next()%8];
    float c = pair[0], s = pair[1];
    switch (r.Next()%3) {
    case 0: return {{{c,-s,0},{s,c,0},{0,0,1}}};
    case 1: return {{{c,0,s},{0,1,0},{-s,0,c}}};
    default: return {{{1,0,0},{0,c,-s},{0,s,c}}};
    }
}
}
