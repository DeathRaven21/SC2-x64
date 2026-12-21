#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
namespace researchmap {
using U=std::uint32_t;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }

struct Input {
    U index;
    U Mode() const { return index%7; }
    U Size() const { return index/7%13; }
    U Seed(U i) const { return 0xe4624adfu+index*1103515245u+73251u*i; }
    U Key(U i) const { return i%7==6 ? Seed(2):Seed(i); }
    std::string Name(U seed) const {
        auto s=std::string((seed>>3)%35,char('A'+seed%26));
        if ((seed&8) && !s.empty()) s[s.size()/2]=0;
        return s;
    }
    template<class F> void Modifiers(U seed,F f) const {
        for (U i=0;i<(seed%5);++i) f(seed+74791*i,seed+17*i);
    }
    template<class F> void Members(U seed,F f) const {
        for (U i=0;i<(seed%7);++i) f((seed+53*i)%512);
    }
};

template<class Driver> int Cases(U count,const char* path) {
    Driver::Setup();
    auto* file=std::fopen(path,"w+b");
    Verify(file);
    for (U i=0;i<count;++i) {
        Driver d;
        Input s{i};
        d.Populate(s);
        std::rewind(file);
        d.Write(file,s);
        auto size=std::ftell(file);
        Verify(size>0);
        std::rewind(file);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        d.Read(file,s);
        Verify(std::ftell(file)==size);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace researchmap
