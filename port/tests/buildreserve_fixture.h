#pragma once
#include "cmdlist_fixture.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace reserves {
using cmdlist::Check;
using cmdlist::Show;
using cmdlist::U;
inline constexpr unsigned slots=4;
struct Item { int x,y; U u,c; };
inline std::vector<Item> Generate(U seed) {
    std::vector<Item> v;
    U count=seed%35;
    auto random=[&] { seed=1664525u*seed+1013904223u;return seed; };
    for (U i=0;i<count;++i) {
        int x=int(random()%7)-3,y=int(random()%7)-3;
        if (i==2) x=INT32_MIN;
        if (i==3) x=INT32_MAX;
        if (i && i%5==0) { x=v.front().x; y=v.front().y; }
        v.push_back({x,y,random()%(slots+1),random()%(slots+1)});
    }
    return v;
}
template<class T,class F> void Chain(T first,const std::vector<T>& slots,F next) {
    std::putchar('/');
    for (auto p=first;p;p=next(p)) {
        auto pos=std::find(slots.begin(),slots.end(),p);
        Check(pos!=slots.end());
        Show(U(pos-slots.begin()));
    }
}
template<class Driver> int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Driver d;
        auto input=Generate(i);
        for (auto& item:input) d.Insert(item);
        d.Trace();
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        // Odd cases present unsorted, repeated cells directly to the loader.
        d.Save(f,(i&1)?&input:nullptr);
        long end=std::ftell(f);
        Check(end>0);
        std::rewind(f);
        for (int ch;(ch=std::fgetc(f))!=EOF;) std::printf("%02x",ch);
        std::rewind(f);
        d.Insert({17,-4,0,1});
        d.Load(f,i&1);
        Check(std::ftell(f)==end);
        std::fclose(f);
        d.Trace();
        d.Erase(i);
        d.Trace();
        d.Expire(i%slots,(i/slots)%slots);
        d.Trace();
        std::puts("");
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace reserves
