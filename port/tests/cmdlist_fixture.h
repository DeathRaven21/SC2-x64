#pragma once
#include "dispatchmap_fixture.h"

namespace cmdlist {
using dispatchmap::Check;
using dispatchmap::U;
inline constexpr unsigned slots=5;
inline void Show(U value) { std::printf("%x ",value); }

template<class Driver> int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Driver d;
        for (U j=0;j<(i*11)%17;++j) d.Push((i*7+j*5)%(slots+1));
        d.CheckList();
        if (i%5==3) {
            d.Reserve(36);
            d.Reserve(18);
            d.CheckList();
        }
        d.Resize((i*3)%22);
        d.CheckList();
        for (U j=0;j<i%13;++j) d.Push((i+3*j)%(slots+1));
        d.CheckList();
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f);
        long end=std::ftell(f);
        Check(end>0);
        std::rewind(f);
        for (int ch;(ch=std::fgetc(f))!=EOF;) std::printf("%02x",ch);
        std::rewind(f);
        d.Resize(i%6);
        d.Load(f);
        Check(std::ftell(f)==end);
        std::fclose(f);
        d.CheckList();
        d.Resize(0);
        d.CheckList();
        std::puts("");
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace cmdlist
