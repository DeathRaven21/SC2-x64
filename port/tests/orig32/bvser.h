#pragma once
#include "orig32.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

namespace bvser32 {
using U = uint32_t;
inline U& Word(U address) { return *reinterpret_cast<U*>(address); }
inline U Slot(U object,U index) { return Word(Word(object)+4*index); }
inline U Lookup(U descriptor) { return Call(0xb5c4a0,{},{descriptor}); }

static int __cdecl AtExit(void*) { return 0; }
[[maybe_unused]] static int __cdecl Print(char* dest,size_t count,const char* fmt,va_list ap) {
    return _vsnprintf(dest,count,fmt,ap);
}
static size_t __cdecl Read(void* p,size_t s,size_t n,FILE* f) { return std::fread(p,s,n,f); }
static size_t __cdecl Write(const void* p,size_t s,size_t n,FILE* f) { return std::fwrite(p,s,n,f); }
static int __cdecl Eof(FILE* f) { return std::feof(f); }
static int __cdecl Error(FILE* f) { return std::ferror(f); }

inline void Redirect() {
    HookJump(0xefdfec,reinterpret_cast<void*>(&AtExit));
#ifndef SC2_TEST_GAME_PRINTF
    HookJump(0xf21edc,reinterpret_cast<void*>(&Print));
#endif
    HookJump(0xf04eea,reinterpret_cast<void*>(&Read));
    HookJump(0xf01469,reinterpret_cast<void*>(&Write));
    HookJump(0xf058f5,reinterpret_cast<void*>(&Eof));
    HookJump(0xf05929,reinterpret_cast<void*>(&Error));
}

inline void Register() {
    Call(0x401020); // BVIntSet
    Call(0x401170); // serializer
    Call(0x4022f0); // fastvector<unsigned>
    Call(0xb5dff0); // unsigned int
}

struct Set {
    U first,unused;
    U *start,*end,*cap,*original;
    U small[2];
    Set() { Call(0x402ec0,{0,P(this)}); }
    ~Set() { Call(0x402df0,{0,P(this)}); }
    Set(const Set&)=delete;
    void* Words() { return &start; }
};
static_assert(sizeof(Set)==0x20);

// Stack-resident binary archive wrappers. The caller owns the FILE.
struct Writer {
    U data[0x2c/4]{};
    explicit Writer(FILE* file) {
        U shared[]{P(file),0};
        Call(0xb5b980,{0,0,0,0,P(this),P(shared)});
    }
    ~Writer() { Call(Slot(P(this),0),{0,P(this)},{0}); }
    Writer(const Writer&)=delete;
    void Write(U type,void* object) {
        Call(0xb66df0,{P(this),0,0,0,type},{P(object),0});
    }
};
struct Reader {
    U data[0x44/4]{};
    explicit Reader(FILE* file) {
        U shared[]{P(file),0};
        Call(0xb5b340,{0,0,0,0,P(this),P(shared)});
    }
    ~Reader() { Call(Slot(P(this),0),{0,P(this)},{0}); }
    Reader(const Reader&)=delete;
    void Read(U type,void* object) {
        Call(0xb66560,{type,0,0,0,P(this)},{P(object),0});
    }
};
} // namespace bvser32
