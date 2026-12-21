#pragma once
#include "float_fixture.h"
#include <vector>

namespace tex_test {
using U=std::uint32_t;
static inline void Check(bool ok) { if (!ok) std::abort(); }
static std::vector<char> file;
static bool missing,driverFailure,ready,missingRequest;
static U skipLevels,width,height,option,serial;
static void Begin(unsigned i) {
    floats::Random r{0x442530u+i};
    skipLevels=r.Next()%12;
    width=r.Next();
    height=r.Next();
    option=r.Next();
    missing=driverFailure=ready=missingRequest=false;
    serial=0;
    file.resize(1+r.Next()%1000);
    for (auto& c:file) c=char(r.Next());
}
static U Hash(const char* p,std::size_t n) {
    U h=2166136261u;
    for (std::size_t i=0;i<n;++i) h=(h^static_cast<unsigned char>(p[i]))*16777619u;
    return h;
}
static void Loading(const char* path) {
    std::printf("r[%s]%d ",path,int(missing));
}
static void Request(const char* path) {
    std::printf("q[%s]%d ",path,int(missingRequest));
}
static void Resolve(const char* path,U flags,bool fallback) {
    std::printf("l[%s]%u/%d ",path,flags,int(fallback));
}
static void Data(const char* name,const char* p,std::size_t n,U source,U type,U usage,
                 U format,U levels,U skip,U w,U h,U extra) {
    std::printf("d[%s]%u/%08x:%u,%u,%u,%u,%u,%u,%u,%u,%u ",name,U(n),Hash(p,n),
                source,type,usage,format,levels,skip,w,h,extra);
}
static void Sheet(float x,float y,float z,U w,U h,U extra,bool texture) {
    std::printf("s%08x,%08x,%08x/%u,%u,%u,%d ",floats::Bits(x),floats::Bits(y),
                floats::Bits(z),w,h,extra,int(texture));
}
static void Driver() { std::printf("create%u/%d ",++serial,int(driverFailure)); }
} // namespace tex_test
