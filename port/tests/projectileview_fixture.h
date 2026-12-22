#pragma once
#include "prim_batch_fixture.h"
#include <string>

namespace projectileview {
using floats::Print;
using floats::Bits;
using U=std::uint32_t;
using gpg::Vector3;
using gpg::Vector4;
inline void Check(bool ok) { if (!ok) std::abort(); }

constexpr U Max=24;
struct Entity {
    U id;
    Vector3 position,previous;
    float fade;
    bool mesh,icon,dead;
};
struct View {
    U count;
    Entity objects[Max];
    gpg::Matrix4 vp{{{.03125f,.125f,0,.00025f},{.0625f,.015625f,0,.001f},
                      {.012f,-.024f,1,-.001f},{-1,-.875f,.5f,1}}};
    Vector4 scaled{2,-.5f,.75f,0};
    float width,height,fraction;
    bool enabled;
    U color;
    float halfWidth;
    int interval;
};
inline std::string Path(U j,bool icon) {
    return !icon ? "" : j%7==2 ? "icons/long_projectile_name.dds" : "p"+std::to_string(j);
}
inline bool Lookup(const char* name) {
    std::printf("%s ",name);
    return std::strcmp(name,"p5")!=0;
}
inline void Record(U id,U counter,bool visible,unsigned n,unsigned cap,const void* positions) {
    Print(id);Print(counter);Print(U(visible));Print(n);Print(cap);
    Print(geometry::Digest(positions,n*12));
}
} // namespace projectileview
