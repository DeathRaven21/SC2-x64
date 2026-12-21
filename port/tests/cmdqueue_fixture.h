#pragma once
#include "cmdlist_fixture.h"

namespace cmdqueue {
using cmdlist::Check;
using cmdlist::Show;
using cmdlist::slots;
using cmdlist::U;
constexpr unsigned listeners=4;
template<class Driver> int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Driver d(i%3!=0);
        for (U k=0;k<i%15;++k) d.Push(false,(i+5*k)%(slots+1));
        for (U k=0;k<i%12;++k) d.Push(true,(i+3*k)%(slots+1));
        for (U j=0;j<i%7;++j) d.Subscribe((j*3+i)%listeners);
        d.Values(i%51,0u-i,i*0x107d05u);
        d.Trace();
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f,i%5);
        long end=std::ftell(f);
        Check(end>0);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        d.Load(f,i%5);
        Check(std::ftell(f)==end);
        std::fclose(f);
        d.Trace();
        d.Notify(i%6);
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace cmdqueue
