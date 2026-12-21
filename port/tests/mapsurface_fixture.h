#pragma once
#include "heighttrace_fixture.h"
#include "geolines_fixture.h"
#include <limits>

namespace surfacetest {
using floats::Print;
using floats::Bits;
using gpg::Vector3;
using U=std::uint32_t;

struct Scene {
    unsigned index;
    bool wet;
    float water,offset;
    lines::Case mesh{};
    gpg::Plane plane;
    Vector3 unusual;
    Scene(unsigned i,Vector3 a,Vector3 b)
        : index(i),wet((i/3)%2),water(i%5==2 ? 1.f : a.x*128+64),
          offset(b.x*3.14159f),plane{a,b.z},unusual(b) {
        // A plate can lie above or below the terrain and the water.
        const float y=b.y*250+180;
        mesh.vertices[1].p={-128,y,-128};
        mesh.vertices[2].p={-128,y,128};
        mesh.vertices[3].p={128,y,-128};
        mesh.vertices[4].p={128,y,-128};
        mesh.vertices[5].p={-128,y,128};
        mesh.vertices[6].p={128,y,128};
        mesh.Record({{-128,y-.1f,-128},{128,y+.1f,128}},0,2,true);
        constexpr auto nan=std::numeric_limits<float>::quiet_NaN();
        switch (i%5) {
        case 1: unusual.x=nan; break;
        case 2: unusual.y=nan; break;
        case 3: unusual.z=nan; break;
        case 4: unusual.x=std::numeric_limits<float>::infinity(); break;
        }
    }
    bool WithTree() const { return (index/7)%2; }
};
constexpr int layers[]={0,32,1,2,3,4,8,16,12,20,24,31};
} // namespace surfacetest
