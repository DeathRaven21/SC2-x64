#pragma once
#include "disk_fixture.h"
#include <array>
#include <direct.h>
#include <windows.h>

namespace cachetest {
using disk_fixture::U;
using disk_fixture::Save;
using Bytes=disk_fixture::Bytes;
static constexpr char global[]="/effects/global_constants.hlsl";
static bool real;
static U loaded;
static void Name(const char* s) { std::printf("[%s]",s); }
static void Data(const void* data,U size) {
    Expect(std::fwrite(&size,4,1,stdout)==1);
    if (size) Expect(data && std::fwrite(data,1,size,stdout)==size);
}
static void Header(const void* digest,U count) {
    loaded=count;
    Data(digest,16);
    Data(&count,4);
}
static void Record(const char* name,const char* entry,U flags,bool option,
                   const void* hash,U count) {
    Name(name);
    Name(entry);
    std::printf(" %x %u %u ",flags,option,count);
    Data(hash,16);
}
static void Preset(const char* path) {
    Expect(!std::strcmp(path,"/effects/state_presets.lua"));
    Name(path);
}
static void Compile(const char* path,const char* name,bool cache) {
    Expect(cache && !real);
    std::printf("refresh");
    Name(path);
    Name(name);
}
static Bytes Make(U n) {
    auto add=disk_fixture::Add;
    Bytes data;
    auto str=[&](const char* s) { data.insert(data.end(),s,s+std::strlen(s)+1); };
    // Digest of the three bytes "abc" in both HLSL fixture files.
    auto digest=[&](bool valid) {
        unsigned char h[]{0x90,0x01,0x50,0x98,0x3c,0xd2,0x4f,0xb0,
                          0xd6,0x96,0x3f,0x7d,0x28,0xe1,0x7f,0x72};
        if (!valid) h[n%16]^=0x80;
        data.insert(data.end(),h,h+16);
    };
    add(data,n%7==4?7:8,4);
    digest(n%3!=1);
    U records=n%23;
    add(data,records,4);
    for (U i=0;i<records;++i) {
        str(i%6==3 ? "/effects/missing.hlsl" :
            i&1 ? "/other/PRIMARY.HLSL" : "/effects/primary.hlsl");
        str(i%4==1 ? "Technique" : "LongerThanSmallStringCapacity");
        add(data,357*i+n,4);
        add(data,i&1,1);
        digest(i%5!=0);
        add(data,i%4,4);
        for (U k=0;k<i%4;++k) {
            str(k==0?"SHADOW":"TINT");
            str(k==2?"COLOR":k?"0":"1");
        }
        for (U stage=0;stage<2;++stage) {
            U size=4*((n+stage*33+i)%139+1);
            add(data,size,4);
            for (U k=0;k<size;++k) data.push_back(char(n^i^k^stage));
        }
    }
    return data;
}
} // namespace cachetest
