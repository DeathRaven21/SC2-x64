#pragma once
#include "orig32.h"
#include <cstdio>
#include <cstring>

struct BaseIO {
    virtual void* Alloc(size_t) = 0;
    virtual void Free(void*) = 0;
    virtual void* AllocSection(unsigned, unsigned) = 0;
    virtual void FreeSection(unsigned, void*) = 0;
    virtual void* Open(const char*) = 0;
    virtual void Close(void*) = 0;
    virtual bool Read(void*, void*, unsigned) = 0;
};

struct File {
    BaseIO* io;
    unsigned count;
    struct Section { unsigned size; uint8_t* data; } *sections;
    File(BaseIO& src) { Call(0xb7c1c0, {P(this),P(&src)}); }
    File(const File& f) { Call(0xb7c1d0, {0,0,0,0,0,P(this)}, {P(&f)}); }
    ~File() { Call(0xb7c260, {0,0,0,0,P(this)}); }
    void Unload() { Call(0xb7c680, {0,0,0,0,P(this)}); }
    static const char* ErrorName(unsigned code) {
        return reinterpret_cast<const char*>(Call(0xb7c6d0, {code}));
    }
    static bool Probe(const char* name) { return (Call(0xb7be20, {P(name)}) & 255) != 0; }
    unsigned Load(const char* name, int64_t& t, unsigned& bytes) {
        return Call(0xb7c270, {0,P(this)}, {P(name),P(&t),P(&bytes)});
    }
    unsigned Count() const { return sections ? count : 0; }
    unsigned Size(unsigned i) const { return Call(0xb7bd30, {P(this),0,i}); }
    const uint8_t* Data(unsigned i) const { return sections[i].data; }
    const uint8_t* Resolve(unsigned i, unsigned offset) const {
        const uint8_t* p;
        memcpy(&p, Data(i) + offset, 4);
        return p;
    }
};

static int __stdcall Counter(int64_t* p) { static int64_t n; *p = ++n; return 1; }
static int __stdcall Frequency(int64_t* p) { *p = 10000000; return 1; }
