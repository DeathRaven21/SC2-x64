#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include "../include/gpg/Collision.h"
#include <algorithm>
#include <string>

namespace skydome {
using U=unsigned;
using floats::Print;
using gpg::AxisAlignedBox;
using gpg::Matrix4;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U serial;
inline unsigned char vertices[96],indices[72];

inline void Format(U n) { Print(1u); Print(n); }
inline void Layout() { Print(2u); }
inline void Lock(U kind,U start,U count,U flags) {
    Print(3u); Print(kind); Print(start); Print(count); Print(flags);
}
inline void Unlock(U kind) {
    Print(4u);
    if (kind==1) Print(vertices);
    else Print(indices);
}
inline void Compile(const char* file,const char* technique,const char* state,U type,bool a,bool b) {
    std::printf("(%s %s %s) ",file,technique,state);
    Print(type); Print(U(a)); Print(U(b));
}
inline U stages[]={0,5,7};
inline void Binding(U id,const char* name,const char* sampler) {
    Print(id); std::printf("[%s %s] ",name,sampler);
}
inline void Texture(const char* name,bool fallback) {
    std::printf("<%s> ",name);
    Print(U(fallback));
}
inline void Draw(U type,U start,U vertices,U indices,U first,U base) {
    Print(5u); Print(type); Print(start); Print(vertices); Print(indices); Print(first); Print(base);
}

template<class Test> int Run(U n) {
    for (serial=0;serial<n;++serial) {
        std::printf("%u ",serial);
        floats::Random random{0xea5608e1u^serial};
        auto f=[&] {return random.Value();};
        AxisAlignedBox box{{-f(),-f(),-f()},{f(),f(),f()}};
        float plane=serial%4==0 ? box.low.y : f();
        Test sky;
        sky.Bounds(box,plane);
        std::string path="/textures/environment/sky_"+std::to_string(serial)+".dds";
        if (serial&1) sky.Change(path);
        for (U j=0;j<4;++j) {
            Matrix4 matrix;
            for (auto& row:matrix.row) for (auto& x:row) x=f();
            if (j==1) {
                if (serial%3==0) sky.Change(path);
                if (serial%3==1) sky.Invalidate();
            }
            if (j==2) sky.Bounds(box,f());
            if (j==3) sky.Release();
            sky.DrawView(matrix);
        }
        std::puts("");
    }
    return 0;
}
} // namespace skydome
