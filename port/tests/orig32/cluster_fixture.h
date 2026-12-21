#pragma once
#include "orig32.h"
#include <cstdlib>
#include <cstring>

inline uint32_t Bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float Float(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
struct Handle {
    uint8_t* data = nullptr;
    Handle() = default;
    Handle(const Handle& c) { Call(0xb70fb0, {0, P(this)}, {P(&c)}); }
    Handle& operator=(const Handle& other) {
        Call(0xb7a710, {0,0,0,0,P(this),P(&other)});
        return *this;
    }
    ~Handle() { Call(0xb70fd0, {0, P(this)}); }
    void Assign(const uint16_t* nodes, const int8_t* edges, unsigned n) {
        Call(0xb706b0, {}, {P(this), P(nodes), P(edges), n});
    }
    uint8_t* Get() const { return data; }
    unsigned Size() const { return Call(0xb70570, {P(this)}); }
    uint32_t Hash() const { return Call(0xb70690, {P(this)}); }
    int Compare(const Handle& other) const { return int(Call(0xb705f0, {P(this), P(&other)})); }
    int Find(uint16_t p) const { return int(Call(0xb710c0, {P(this), 0, unsigned(p >> 8)}, {p & 255u})); }
    bool Connected(unsigned i, unsigned j) const { return (Call(0xb71220, {0, i, j}, {P(this)}) & 255) != 0; }
    float Distance(unsigned i, unsigned j) const { return Float(CallSSE(0xb71030, {0, i, j}, {P(this)})); }
    float Cost(unsigned i, unsigned j) const { return Float(CallSSE(0xb711d0, {0, i, j}, {P(this)})); }
};
template<class T> struct Vec { T *start, *end, *cap, *orig; };
