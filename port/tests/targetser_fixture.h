#pragma once
#include "cmdlist_fixture.h"
#include <cstring>

namespace targetser {
using cmdlist::Check;
using cmdlist::Show;
using cmdlist::U;
struct Sample {
    U type,entity,point[3],bone,mobile,mode;
    Sample(U i) : type(i%5),entity(i/5%3),mobile(i/3%2),mode(i/11%3) {
        U seed=0x6a2010u+i;
        auto random=[&]{ seed=seed*1664525u+1013904223u;return seed; };
        if (type==3) type=~0u;
        if (type==4) type=random();
        for (U& v:point) v=random();
        if (i%7==0) point[0]=0x7f800123;
        if (i%9==0) point[1]=0x80000000;
        bone=i%4==0 ? ~0u:random();
    }
};
inline void Report(U type,U entity,const void* point,U bone,bool mobile) {
    Show(type);Show(entity);
    U bits[3];std::memcpy(bits,point,12);
    for (auto v:bits) Show(v);
    Show(bone);Show(mobile);
}
template<class Driver> int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Driver d;
        Sample input(i);
        d.Assign(input);
        d.Trace();
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f,input.mode);
        long end=std::ftell(f);
        Check(end>0);
        std::rewind(f);
        for (int ch;(ch=std::fgetc(f))!=EOF;) std::printf("%02x",ch);
        std::rewind(f);
        d.Assign(Sample(i+5));
        d.Load(f,input.mode);
        Check(std::ftell(f)==end);
        std::fclose(f);
        d.Trace();
        d.Drop(i&1);
        d.Trace();
        std::puts("");
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace targetser
