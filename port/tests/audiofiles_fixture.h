#pragma once
#include "float_fixture.h"

namespace filetest {
using U=uint32_t;
static char bytes[128];
static U length,status,readLimit,seekMode;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Log(const char* text) { std::printf("[%s]",text); }
static bool Info(const char* path,bool archives,bool platform) {
    std::printf(" i%s:%d:%d",path,archives,platform);
    return status!=1;
}
static bool Opened(const char* path) {
    std::printf(" o%s",path);
    return status!=2;
}
static unsigned SlowRead(char* output,unsigned count) {
    auto n=count>readLimit ? readLimit : count;
    std::printf(" r%u",count);
    std::memcpy(output,bytes,n);
    return n;
}
static int64_t Sought(U mode,U origin,int64_t pos) {
    std::printf(" s%u:%u:%lld",mode,origin,static_cast<long long>(pos));
    if (seekMode==0) return pos;
    if (seekMode==1) return pos+(1ll<<32);
    if (seekMode==2) return -1;
    return pos+1;
}
static void Closed() { std::printf(" x"); }
} // namespace filetest
