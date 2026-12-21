#pragma once
#include "d3dpool_fixture.h"
#include <array>
#include <cstring>
#include <string>

namespace pool {
static std::array<char,511> blob;
static U bytes;
static bool real;
static U uploads;
static U Crc(const char* data,U size) {
    static const auto table=[] {
        std::array<U,256> t{};
        for (U i=0;i<t.size();++i) {
            U r=i;
            for (int k=0;k<8;++k) r=(r>>1)^((r&1)?0xedb88320u:0);
            t[i]=r;
        }
        return t;
    }();
    U r=~0u;
    for (U i=0;i<size;++i) r=table[(r^uint8_t(data[i]))&255]^(r>>8);
    return ~r;
}
static bool ready,readFailed,requestFailed,dropFallback;
static constexpr char errorPath[]="/textures/engine/b_fails_to_load.dds";
static constexpr char absent[]="/missing.dds";
static constexpr char alias[]="A.dds";
static constexpr char path[]="/Textures/Effects/beam_test.DDS";
static constexpr char other[]="/textures/EFFECTS/BEAM_TEST.dds";

static bool Lookup(const char* key,U flags,bool deferred) {
    std::printf("Get[%s]",key);
    Trace('F',flags,deferred);
    return std::strcmp(key,absent)!=0 && (!dropFallback || std::strcmp(key,errorPath)!=0);
}
static bool Read(const char* key) {
    std::printf("Read[%s]",key);
    return !readFailed && std::strcmp(key,absent)!=0;
}
static void RequestPath(const char* key) { std::printf("Request[%s]",key); }
static void ResolvePath(const char* key) { std::printf("Resolve[%s]",key); }
static void Upload(const char* key,const char* data,U size,U source,U usage,U skip) {
    if (real) {
        Check(source==1 && usage==1 && skip==0 && data && size);
        std::printf("%u %08x\n",size,Crc(data,size));
        ++uploads;
        return;
    }
    U hash=2166136261u;
    for (U i=0;i<size;++i) hash=(hash^uint8_t(data[i]))*16777619u;
    std::printf("Upload[%s]",key);
    Image('U',size,hash,0,source,0,usage,0,skip,0,false);
}
static void DumpText(const char* start,const char* end) {
    std::printf("Dump[%.*s]",int(end-start),start);
}
} // namespace pool
