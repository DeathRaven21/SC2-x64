#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace research {
using U=std::uint32_t;
static U trial;
static void Check(bool b) {
    if (!b) { std::fprintf(stderr,"research command fixture failed at %u\n",trial); std::abort(); }
}
template<class T> void Print(const T& t) {
    static_assert(sizeof(T)%4==0);
    U words[sizeof(T)/4];
    std::memcpy(words,&t,sizeof(t));
    for (U v:words) std::printf(" %08x",v);
}
struct Values { U a,b,id,status,kind,extra; };
static int Version() { return int((trial/4)%5)-1; }

template<class D> int Cases(int argc,char** argv,const char* path) {
    D::Init();
    auto f=std::fopen(path,"w+b");
    Check(f);
    U seed=0x6291c0;
    auto next=[&]() { return seed=seed*1664525+1013904223; };
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (trial=0;trial<n;++trial) {
        Values v{next(),next(),next(),next(),trial%3==2 ? next() : trial%3,next()};
        if (!trial) v={0,~0u,~0u,~0u,0,0};
        D d;
        d.Setup(v);
        std::rewind(f);
        d.Save(f);
        long len=std::ftell(f);
        Check(len>0);
        std::rewind(f);
        std::putchar(' ');
        for (long j=0;j<len;++j) {
            auto c=std::fgetc(f);
            Check(c!=EOF);
            std::printf("%02x",c);
        }
        std::rewind(f);
        d.Read(f,v);
        Check(std::ftell(f)==len);
        std::puts("");
    }
    Check(!std::fclose(f) && !std::remove(path));
    return 0;
}
} // namespace research
