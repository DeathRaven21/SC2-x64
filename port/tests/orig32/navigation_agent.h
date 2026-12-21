#pragma once
#include "orig32.h"
#include <cstring>
#include <cstdlib>

namespace nav32 {
using U=std::uint32_t;
using B=std::uint8_t;
inline U Read(U p) { U u;std::memcpy(&u,reinterpret_cast<void*>(p),4);return u; }
inline void Write(U p,U v) { std::memcpy(reinterpret_cast<void*>(p),&v,4); }
inline B& Byte(U p) { return *reinterpret_cast<B*>(p); }
inline void Redirect() {
    Write(0x18f8b20,1);
    Write(0x18f95e8,1);
    Write(0x18f95ec,1);
}
struct Grid {
    std::uint16_t w,h;
    U count,origin;
    const B* bytes;
    U owner[3]{P(this),100};
    Grid(int width,int height,const B* b,U where=0)
        : w(width),h(height),count(w*h),origin(where),bytes(b) {}
};
struct Route {
    U path[0x80/4]{},route=P(path),link=P(&route),owner[3]{P(&link),100,1};
    U head[6]{0,0,0x1000000,P(head),P(head),P(head)};
    Route() { path[0x4c/4]=P(head); }
    U Size() const { return path[0x44/4]; }
    void Add(U id,U cell) {
        U out[2]{},entry[]{id,cell,0xffff};
        Call(0xb4ec50,{P(path)+0x44},{P(out),P(entry),P(entry+1)});
    }
    ~Route() {
        U old=~0u;
        while (Size()) {
            if (Size()>=old) std::abort();
            old=Size();
            U id=Read(head[3]);
            if (!(Call(0xb4af70,{0,0,0,0,id,P(path)})&255)) std::abort();
        }
    }
};
struct Agent {
    U agent[0x100/4]{},a=P(agent);
    U params[0x40/4]{},desc=P(params);
    U group[0xb0/4]{},g=P(group),handle[3]{g,100,1};
    U slots[3][16]{},leader[0x100/4]{};
    Agent() {
        Set(8,desc);
        group[0x84/4]=P(slots);
        Write(a+0xc2,0xffff);
    }
    void Set(U off,U v) { Write(a+off,v); }
    U Get(U off) const { return Read(a+off); }
    B& Flag(U off) { return Byte(a+off); }
};
} // namespace nav32
