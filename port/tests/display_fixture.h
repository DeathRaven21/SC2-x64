#pragma once
#include "float_fixture.h"
#include "../include/gpg/Display.h"
using namespace gpg::gal;
using U = uint32_t;
static inline void Word(U x) { floats::Print(x); }
static inline U Pointer(const void* p) { return U(reinterpret_cast<uintptr_t>(p)); }
template<class H> static void DumpHead(const H& h) {
    Word(Pointer(h.focusWindow)); Word(Pointer(h.deviceWindow)); Word(h.deviceId); Word(h.vendorId);
    Word(h.fullscreen);
    floats::Print(h.mode);
    Word(h.sampleType); Word(h.sampleQuality);
    std::printf("%s ",h.adapterName.c_str());
    Word(U(h.samples.size()));
    for (auto& s : h.samples) {
        Word(s.type); Word(s.quality); std::printf("%s ",s.description.c_str());
    }
    Word(U(h.modes.size()));
    for (auto& m : h.modes) floats::Print(m);
    for (auto v : {&h.textureFormats,&h.targetFormats,&h.depthFormats}) {
        Word(U(v->size()));
        for (auto x : *v) Word(x);
    }
    std::puts("");
}
template<class C> static void DumpContext(const C& c) {
    Word(U(c.api)); Word(c.option08); Word(c.adapter); Word(c.vsync); Word(c.supportsInstancing); Word(c.supportsFloat16);
    Word(c.vertexProfile); Word(c.pixelProfile); Word(c.maxPrimitiveCount); Word(c.maxVertexIndex);
    Word(U(c.heads.size()));
    std::puts("");
    for (auto& h : c.heads) DumpHead(h);
}
