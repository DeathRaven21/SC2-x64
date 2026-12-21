#pragma once
#include "float_fixture.h"
#include <string>

namespace unitweak {
using U=std::uint32_t;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Text(const std::string& s,void* p) {
    if (!p) { Verify(s=="NULL"); return; }
    auto prefix=std::string("[IUnit at 0x");
    Verify(s.compare(0,prefix.size(),prefix)==0 && s.back()==']');
    Verify(std::strtoull(s.c_str()+prefix.size(),nullptr,16)==std::uintptr_t(p));
}

template<class State> int Run(int count,const char* file) {
    State::Setup();
    floats::Random r{0x5e45f0};
    for (int i=0;i<count;++i) {
        State a;
        for (int j=0;j<64;++j) a.Link(r.Next()%12,r.Next()%4);
        for (int j=0;j<4;++j) a.Link(j,j);
        a.Trace();
        auto f=std::fopen(file,"w+b");
        Verify(f);
        a.Save(f);
        std::rewind(f);
        int c;
        while ((c=std::fgetc(f))!=EOF) std::printf("%02x",c);
        std::rewind(f);
        State b;
        for (int j=0;j<12;++j) b.Link(j,1+(j%3));
        b.Load(f);
        Verify(!std::fclose(f));
        b.Trace();
        unsigned first=i%3+1;
        b.Destroy(first);
        b.Trace();
        for (unsigned j=1;j<=3;++j) if (first!=j) b.Destroy(j);
        b.Trace();
        std::putchar('\n');
    }
    if (count) Verify(!std::remove(file));
    return 0;
}
} // namespace unitweak
