#pragma once
#include "orig32.h"
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace watch32 {
using U=uint32_t;
struct Text {
    U proxy;
    union { char small[16]; const char* heap; };
    U size,capacity;
    explicit Text(const char* p) : proxy(0),size(std::strlen(p)),capacity(size<16?15:size) {
        if (size<16) std::memcpy(small,p,size+1);
        else heap=p;
    }
    const char* c_str() const { return capacity<16 ? small : heap; }
};
struct Event { Text path; U action; uint64_t value; };
static_assert(sizeof(Text)==0x1c && sizeof(Event)==0x28);
struct Events { U proxy; Event *first,*last,*end; };
struct Listener {
    U vf,prev,next,owner;
    Events events;
    U patterns[4];
};
static_assert(sizeof(Listener)==0x30);
static U host[8];
static void Install() {
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    host[0]=host[1]=P(host);
    *reinterpret_cast<U*>(0x18ca490)=P(host);
}
static inline void SendEvent(Listener* listener,const char* name,U action,uint64_t value) {
    Event event{Text(name),action,value};
    Call(0x47e540,{0,P(listener)},{P(&event)});
}
static bool Empty() { return host[0]==P(host) && host[1]==P(host); }
} // namespace watch32
