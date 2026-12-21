#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace sticmd {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Value(U i,U j) { return i*0x91af5d03u+j*0x08ac7605u; }
inline U Float(U i,U j) {
    constexpr U special[]{0,0x80000000,0x7f804123,0xffc01234,0x7f800000};
    return i%7<5 ? special[(i+j)%5] : Value(i,j);
}
inline void Show(U bits) { std::printf(" %08x",bits); }
inline void Raw(const void* p,U bytes) {
    for (U i=0;i<bytes;i+=4) {
        U x;
        std::memcpy(&x,static_cast<const char*>(p)+i,4);
        Show(x);
    }
}
inline void Payload(const char* s,U n) {
    std::printf(" %u:",n);
    for (U i=0;i<n;++i) std::printf("%02x",static_cast<unsigned char>(s[i]));
}
inline std::string Script(U i) {
    constexpr const char* entries[]={"nil","nil","false","true","-0.25","'hello\\000world'",
        "'a rather long string payload'","{12,true,'text'}","{build={1,2,3},name='nested',ok=true}"};
    return std::string("payload=")+entries[i%9];
}

struct Sample {
    U id,formation,pose[5],type,target[10],extra[4];
    U ids,cells,tag;
    bool entity;
    explicit Sample(U i) : id(Value(i,1)),formation(Value(i,2)),type(i%46),
        ids((i*3)%11),cells(i%9),tag(Value(i,7)),entity(i%3!=0) {
        for (U j=0;j<5;++j) pose[j]=Float(i,j);
        for (U j=0;j<10;++j) target[j]=j%5==0 ? i/(j?3:1)%3 : j%5==1 ? Value(i,j) : Float(i,j);
        for (U j=0;j<4;++j) extra[j]=j<2 ? Value(i,20+j) : Float(i,20+j);
    }
};

template<class Driver>
int Cases(U count,const char* path) {
    Driver d;
    for (U i=0;i<count;++i) {
        auto* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f,i,Sample(i));
        auto size=std::ftell(f);
        Check(size>40);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        d.Load(f,i);
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::puts("");
    }
    std::remove(path);
    return 0;
}
} // namespace sticmd
