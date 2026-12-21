#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace anibind {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(U x) { std::printf("%x,",x); }
struct Value {
    int index;
    unsigned short flags;
    short extra;
};
static_assert(sizeof(Value)==8);
struct Sample {
    U k;
    U seed=k*0x75412757u;
    U n=seed%18;
    Value At(U i) const {
        U word=seed+(i+1)*0xdde435dbu;
        return {int((word>>9)%33)-1,static_cast<unsigned short>(word),short(word>>16)};
    }
};
template<class T> int Run(int argc,char** argv,const char* path) {
    T::Init();
    U n=argc>1?std::atoi(argv[1]):512;
    for (U k=0;k<n;++k) {
        T driver;
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        Sample s{k};
        driver.Populate(s);
        driver.Save(f,s);
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        driver.Load(f,s);
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::puts("");
    }
    std::remove(path);
    T::Finish();
    return 0;
}
} // namespace anibind
