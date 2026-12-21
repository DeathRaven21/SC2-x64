#pragma once
#include "orig32.h"
#include "../display_fixture.h"
namespace display32 {
struct String {
    U proxy;
    union { char buf[16]; char* ptr; };
    U len, capacity;
    const char* c_str() const { return capacity < 16 ? buf : ptr; }
    void Set(const std::string& s) {
        capacity = 15;
        len = 0;
        buf[0] = 0;
        Call(0x405770,{0,P(this)},{P(s.c_str()),unsigned(s.size())});
    }
};
template<class T> struct List {
    U proxy;
    T* first;
    T* last;
    T* cap;
    unsigned size() const { return first ? unsigned(last - first) : 0; }
    T* begin() const { return first; }
    T* end() const { return last; }
    void Allocate(unsigned n) {
        if (!n) return;
        first = static_cast<T*>(std::calloc(n,sizeof(T)));
        if (!first) std::abort();
        last = cap = first+n;
    }
    void Set(const std::vector<T>& v) {
        if (!v.empty()) { Allocate(unsigned(v.size())); std::memcpy(first,v.data(),v.size()*sizeof(T)); }
    }
};
struct Sample { U type, quality; String description; };
struct Head32 {
    U vf;
    void *focusWindow, *deviceWindow;
    U deviceId, vendorId;
    uint8_t fullscreen;
    DisplayMode mode;
    U sampleType, sampleQuality;
    String adapterName;
    List<Sample> samples;
    List<DisplayMode> modes;
    List<U> textureFormats, targetFormats, depthFormats;
    void Init(const Head& h) {
        Call(0xb95b60,{0,P(h.focusWindow),P(h.deviceWindow)},
             {P(this),h.fullscreen,h.mode.width,h.mode.height,h.mode.refresh});
        if (vf != 0x133f834) std::abort();
    }
    void Extra(const Head& h) {
        deviceId = h.deviceId; vendorId = h.vendorId;
        sampleType = h.sampleType; sampleQuality = h.sampleQuality;
        adapterName.Set(h.adapterName);
        modes.Set(h.modes);
        samples.Allocate(unsigned(h.samples.size()));
        for (unsigned i=0; i<samples.size(); ++i) {
            samples.first[i].type = h.samples[i].type;
            samples.first[i].quality = h.samples[i].quality;
            samples.first[i].description.Set(h.samples[i].description);
        }
        textureFormats.Set(h.textureFormats);
        targetFormats.Set(h.targetFormats);
        depthFormats.Set(h.depthFormats);
    }
};
struct Context32 {
    U vf, api;
    uint8_t option08;
    U adapter;
    uint8_t vsync, supportsInstancing, supportsFloat16;
    U vertexProfile, pixelProfile, maxPrimitiveCount, maxVertexIndex;
    List<Head32> heads;
    void Init(U type) {
        Call(0xb95d70,{P(this),type});
        if (vf != 0x133f83c) std::abort();
    }
    void Copy(const Context32& c) {
        if (Call(0xb9bbf0,{P(&c),0,0,0,0,P(this)}) != P(this)) std::abort();
    }
    void Destroy() { Call(0xb95db0,{0,P(this)}); }
};
static_assert(sizeof(Context32)==0x34 && sizeof(Head32)==0x98 && sizeof(Sample)==0x24);
}
