#pragma once
#include "dispatchmap_fixture.h"

namespace dispatchmap {
constexpr U slots=16;
inline void Show(U key,U value) { std::printf(" %u=%u",key,value); }

template<class Driver> int Cases(U n,const char* path) {
    Driver::Init();
    for (U i=0;i<n;++i) {
        Driver d;
        U additions=i%25;
        for (U j=0;j<additions;++j) {
            U key=(i+j*7)%slots,value=(i*3+j*11)%(slots+1);
            if (j%3==1) d.Set(key,value);
            else std::printf("%d",d.Add(key,value));
        }
        d.Trace();
        U first=d.Size() ? (i/3)%d.Size():0;
        U last=first+(i*5)%(d.Size()-first+1);
        d.Erase(first,last);
        if (i%4==0) d.Set(slots,i%slots);
        d.Trace();
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        d.Save(f,i%4);
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int ch;(ch=std::fgetc(f))!=EOF;) std::printf("%02x",ch);
        std::rewind(f);
        d.Load(f,i%4);
        Check(std::ftell(f)==size);
        std::fclose(f);
        d.Trace();
        std::puts("");
    }
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace dispatchmap
