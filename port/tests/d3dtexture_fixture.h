#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "float_fixture.h"

namespace texture_test {
using U = uint32_t;
using device_test::Require;
using device_test::Trace;
struct Box { int left,top,right,bottom; };
struct Lock { U flags,level,pitch; void* pixels; };
static bool failCreate,failLock,failUnlock;
static char pixels[32],payload[260];
static U length,number,option;
static void Dump(const char* data,U n) {
    Trace('p',n);
    if (n) {
        static constexpr char hex[]="0123456789abcdef";
        for (U i=0; i<n; ++i) {
            uint8_t b=data[i];
            std::putchar(hex[b>>4]); std::putchar(hex[b&15]);
        }
    }
}
static U Created(U source,U type,U usage,U format,U levels,U skip,U w,U h,U opt,
                 const char* data,U size) {
    Trace('T',source,type,usage,format,levels,skip,w,h,opt,failCreate);
    Dump(data,size);
    return failCreate ? 0 : ++number;
}
static Lock Map(U id,U level,const Box& b,U flags) {
    Trace('l',id,level,b.left,b.top,b.right,b.bottom,flags);
    return {flags,level,0x1000u|id,failLock ? nullptr : pixels};
}
static bool Unmap(U id,U level) {
    Trace('u',id,level,failUnlock);
    return !failUnlock;
}
static void Observe(bool ok,U pitch,void* dest) {
    Trace('m',ok,pitch,dest==pixels,dest==payload);
}
struct IO {
    char data[320]{};
    bool denyWrite=false;
    U Read(char*& pos,char* dest,U n) {
        Trace('r',n);
        Check(pos+n<=data+sizeof data);
        std::memcpy(dest,pos,n);
        pos+=n;
        return n;
    }
    bool Write(char*& pos,const char* from,U n) {
        Trace('w',n);
        if (denyWrite) return false;
        Check(pos+n<=data+sizeof data);
        std::memcpy(pos,from,n);
        pos+=n;
        return true;
    }
    void Fill() {
        std::memcpy(data,&length,4);
        std::memcpy(data+4,payload,length);
    }
    void Result(bool ok,const char* pos) { Trace('a',ok); Dump(data,U(pos-data)); }
};
} // namespace texture_test
