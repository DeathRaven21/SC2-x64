#pragma once
#include "orig32.h"
#include "../effectctx_fixture.h"

namespace effect32 {

struct String {
    uint32_t proxy;
    union { char buf[16]; char* ptr; };
    uint32_t length, capacity;
    char* Text() {
        auto p = capacity < 16 ? buf : ptr;
        if (length > capacity || std::strlen(p) != length) std::abort();
        return p;
    }
};

struct Macro {
    uint32_t vf;
    String name, definition;
    void Dump() {
        if (vf != 0x13a6ccc) std::abort();
        effectctx::Pair(name.Text(),definition.Text());
    }
};

struct Buffer {
    const char* block;
    uint32_t* control;
    const char *first, *last;
    unsigned Owners() const { return control ? control[1] : 0; }
};

struct Context {
    uint32_t vf, source;
    uint8_t flag, pad[3];
    String name, path;
    Buffer bytes;
    uint32_t pool;
    struct { uint32_t proxy; Macro *begin, *end, *limit; } macros;

    void Init() { Call(0xb97df0,{},{P(this)}); }
    void Add(const char* key, const char* value) { Call(0xb98100,{},{P(this),P(key),P(value)}); }
    void Dump() {
        if (vf != 0x13a6cd4 || macros.end > macros.limit) std::abort();
        auto n = macros.begin ? unsigned(macros.end-macros.begin) : 0;
        effectctx::Context(source,flag,name.Text(),path.Text(),bytes.block,bytes.first,bytes.last,
                           bytes.Owners(),bool(pool),n);
        for (auto p = macros.begin; p != macros.end; ++p) p->Dump();
        std::puts("");
    }
    void Drop() { Call(0xb97e60,{0,P(this)},{0}); }
};
static_assert(sizeof(Macro)==0x3c && sizeof(Context)==0x68);

} // namespace effect32
