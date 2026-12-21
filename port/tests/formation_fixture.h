#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>

namespace formation {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr U count=9;
inline void Name(const char* name,int value) { std::printf(" %s=%d",name,value); }
inline void Show(U slot) { std::putchar('0'+int(slot)); }

template<class Driver>
int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Driver d;
        for (U j=0;j<=i%count;++j) d.Add(1,(i+j*2)%count);
        for (U j=0;j<i%(count+1);++j) d.Add(0,(3*i+5*j)%count);
        d.Trace();
        auto* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f,i%3);
        long size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int ch;(ch=std::fgetc(f))!=EOF;) std::printf("%02x",ch);
        std::rewind(f);
        for (U j=0;j<=i%4;++j) d.Add(2,(i+j)%count);
        d.Load(f,i%3);
        Check(std::ftell(f)==size);
        std::fclose(f);
        d.Trace();
        d.Remove(i%count);
        d.Trace();
        std::puts("");
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace formation
