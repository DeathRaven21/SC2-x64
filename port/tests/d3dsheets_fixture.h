#pragma once
#include <array>
#include <memory>
#include <vector>

namespace sheets {
using device_test::Trace;
using device_test::Require;
using U = uint32_t;
constexpr U MaxStreams = 36;
static U strides[MaxStreams], numStreams, nextId;
static bool failNext;
static unsigned char mapping;
static void* Map(U id, U first, U bytes, U flags) {
    Trace('L',id,first,bytes,flags);
    return ((first ^ bytes ^ flags) & 4) ? nullptr : &mapping;
}
static bool Allocate(char kind, U type, U n, U stride, U usage, bool flag) {
    Trace(kind,type,n,stride,usage,flag,failNext);
    if (failNext) { failNext=false; return false; }
    ++nextId;
    return true;
}
} // namespace sheets
