#pragma once
#include "navigation_agent.h"
#include "path_obstacles.h"
#include "../navwave_fixture.h"
#include <malloc.h>

namespace navwave {
using namespace nav32;
struct Original {
    U core[0x64/4]{},w=P(core);
    Grid grid;
    Route route;
    U r=P(route.path);
    explicit Original(const Case& d) : grid(width,height,d.bytes,Pack(d.origin)) {
        Write(r+5,Pack(d.goal)); Write(r+0x64,P(grid.owner));
        Write(w+4,5);
        Call(0xb49f90,{P(&w)});
    }
    ~Original() { Call(0xb479d0,{w}); }
    void Calculate(const Case& d) {
        Out(Call(0xb47870,{d.n.cost,d.n.terrain},{d.w.cost,d.w.terrain})&65535);
        Out(Call(0xb49980,{d.w.cost,d.e.terrain},
            {d.current,d.n.cost,d.s.cost,d.e.cost,d.n.terrain,d.s.terrain,d.w.terrain})&65535);
    }
    void Indices(U op,U n,U salt) {
        U v=w+0x4c,old=(Read(v+4)-Read(v))/4;
        if (!op) Call(0xb4a190,{n,v});
        else Call(op==1 ? 0xb4a310 : 0xb4a1c0,{v,0,n});
        U p=Read(v);
        for (U i=old;i<(Read(v+4)-p)/4;++i) Write(p+4*i,salt+i);
        List(0x4c);
    }
    void Seed() { Out(Call(0xb47a90,{},{w,P(&route.link)})&255); }
    void List(U off) {
        U p=Read(w+off),q=Read(w+off+4);
        Out((q-p)/4);Out(p?(Read(p-4)-p)/4:0);
        for (;p!=q;p+=4) Out(Read(p));
    }
    void Dump() {
        Out(Read(w+6));Out(Read(w+10));Out(Read(w+16));
        Out(Read(w+0x24));Out(Read(w+0x28));Out(Read(w+0x2c));Out(Read(w+0x30));
        Out(Read(w+0x34));Out(Read(w+0x38));Out(Read(w+0x3c));
        Out(Read(w+0x44));Out(Read(w+0x54));Out(Byte(w+0x58));
        Out(Read(w+0x5c));Out(Read(w+0x60));
        List(0x14);List(0x1c);List(0x4c);
        std::fwrite(reinterpret_cast<void*>(Read(w+0x40)),3,Read(w+0x38),stdout);
    }
};
// Keep the executable's own realloc at 0xbbb800. It allocates the new
// block before freeing the previous one, while a CRT realloc may extend
// it in place. This affects the solver's iteration counter at 0xb49819.
// Only the allocator size query needs redirecting to the loader's heap.
__attribute__((regparm(1))) inline U AllocationSize(void* p) { return _msize(p); }
inline void Setup() {
    nav32::Redirect();pathstamp32::Prepare();
    HookJump(0xbbc9d0,reinterpret_cast<void*>(AllocationSize));
}
} // namespace navwave
