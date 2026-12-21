#pragma once
#include "float_fixture.h"
#include <string>

namespace runtime {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf("%x ",x); }
inline void Lexical(const char* type,const std::string& s,const void* addr) {
    if (!addr) { Check(s=="NULL"); return; }
    const auto prefix=std::string("[")+type+" at 0x";
    Check(s.compare(0,prefix.size(),prefix)==0 && s.back()==']');
    Check(std::strtoull(s.c_str()+prefix.size(),nullptr,16)==std::uintptr_t(addr));
}

struct Input {
    U id,mask[2],flags,seed,count,pose[7];
    explicit Input(floats::Random& r) : id(r.Next()),mask{r.Next(),r.Next()},
        flags(r.Next()),seed(r.Next()),count(r.Next()%9) {
        for (auto& x:pose) x=r.Next();
    }
};

template<class State> int Cases(int n,const char* path) {
    State::Init();
    floats::Random r{0x7946d0};
    for (int i=0;i<n;++i) {
        State s;
        Input input(r);
        s.Fields(input);
        for (int j=0;j<26;++j) {
            U k=r.Next()%6;
            s.Point(k,r.Next()%3);
        }
        for (U j=0;j<3;++j) s.Point(j,j);
        s.Trace();
        auto* f=std::fopen(path,"w+b");
        Check(f);
        s.Save(f);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        for (U j=0;j<6;++j) s.Point(j,1+(j%2));
        s.Load(f);
        Check(!std::fclose(f));
        s.Trace();
        s.Destroy(i%2);
        s.Trace();
        s.Destroy(1-i%2);
        s.Trace();
        std::putchar('\n');
    }
    if (n) Check(!std::remove(path));
    State::Finish();
    return 0;
}
} // namespace runtime
