#pragma once
#include "bvser.h"
#include "statvalues.h"

namespace army32 {
using U=uint32_t;
inline void RegisterConstants() {
    for (auto f:{0x1067960,0x1067980,0x10679b0,0x10679f0,0x106c080,
                 0x106afa0,0x106afc0,0x106b000,0x106b020}) Call(f);
}
inline void ReleaseConstants() {
    for (auto f:{0x10a2cb0,0x10a2c50,0x10a2c20,0x10a2c10,
                 0x10a4770,0x109cf40,0x109cf10,0x109cee0,0x109ce80}) Call(f);
}

struct Shared {
    U grid=0,control=0;
    void Release() {
        Call(0x601420,{P(this)});
        control=grid=0;
    }
};
struct Constants {
    U index=0;
    stats32::Text name{},label{};
    bool flag=false;
    Shared grids[8]{};
    Constants(const char* first="",const char* second="") {
        stats32::Init(name,first);
        stats32::Init(label,second);
    }
    ~Constants() {
        for (auto& g:grids) g.Release();
        Call(0x4034a0,{0,P(&label)});
        Call(0x4034a0,{0,P(&name)});
    }
    Constants(const Constants&)=delete;
};
static_assert(sizeof(Constants)==0x80);
} // namespace army32
