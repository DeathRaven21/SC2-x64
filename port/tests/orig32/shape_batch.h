#pragma once
#include "prim_batch.h"

namespace shapes {
using namespace prim32;

struct Session:Geometry {
    Session() { Reserve(); }
    ~Session() { Cleanup(); }
    void SetUV(float u,float v,float x,float y) {
        bias={u,v};
        scale={x,y};
    }
    void Flush() {
        if (!vertices.size()) return;
        Trace();
        if (vertices.size()>=64)
            for (auto p=vertices.start;p!=vertices.end;++p) floats::Print(*p);
        if (indices.size()>=96)
            for (auto p=indices.start;p!=indices.end;++p) std::printf("%04x",unsigned(*p));
        std::puts("");
        Clear();
    }
};
static void __stdcall Submit(Session* s) { s->Flush(); }
static void InitShapes() { HookJump(0x43c680,reinterpret_cast<void*>(&Submit)); }
} // namespace shapes
