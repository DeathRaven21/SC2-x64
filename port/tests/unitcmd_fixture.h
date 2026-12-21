#pragma once
#include "float_fixture.h"
#include <string>
#include <initializer_list>

namespace unitcmd {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
inline void Raw(const void* p,U n) {
    for (U i=0;i<n;i+=4) {
        U v;
        std::memcpy(&v,static_cast<const unsigned char*>(p)+i,4);
        Show(v);
    }
}
inline void Lexical(const std::string& s,const void* p) {
    if (!p) { Check(s=="NULL"); return; }
    auto prefix=std::string("[CUnitCommand at 0x");
    Check(s.compare(0,prefix.size(),prefix)==0 && s.back()==']');
    Check(std::strtoull(s.c_str()+prefix.size(),nullptr,16)==std::uintptr_t(p));
}

template<class State> int Cases(int count,const char* file) {
    State::Init();
    floats::Random random{0x7f2f00};
    for (int i=0;i<count;++i) {
        State s;
        s.Defaults();
        U first=random.Next();
        s.Flags(first,random.Next(),unsigned(i)%52,unsigned(i/5)%4);
        for (U j=0;j<10;++j) {
            U k=random.Next()%4;
            U id=random.Next()%4;
            U repeat=random.Next()%4;
            U index=random.Next();
            s.Insert(k,id,repeat,index);
            s.Trace();
        }
        for (U j=0;j<7;++j) s.Attach(random.Next()%6);
        U action=random.Next();
        s.Notify(action);
        auto* f=std::fopen(file,"w+b");
        Check(f);
        s.Save(f,random.Next());
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        s.Load(f);
        Check(!std::fclose(f));
        s.Notify(action>>12);
        s.Trace();
        s.Destroy(1+i%3);
        s.Trace();
        std::putchar('\n');
    }
    if (count) Check(!std::remove(file));
    State::Finish();
    return 0;
}
} // namespace unitcmd
