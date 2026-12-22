#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace voicebuffer {
using U=std::uint32_t;
inline U trial,mode;
inline void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"voice buffer trial %u\n",trial);std::abort(); }
}
inline void Event(char tag) { std::putchar(tag); }
inline bool Available() { Event('A');return mode!=1; }
inline bool Create(U flags,U length,U channels,U rate,U format,U decode) {
    Check(flags==0x4ca && length==0x8000000 && channels==1 && rate==11025 && format==2 && decode==2048);
    Event('C');return mode!=3;
}
inline bool Play(int index,bool paused) {
    Check(index==-1 && !paused);
    Event('P');return mode!=4;
}
inline bool Category(const char* name) {
    Check(!std::strcmp(name,"VO"));
    Event('V');return mode!=5;
}
inline bool Group() { Event('G');return mode!=6; }
inline void Mix(U* values) {
    Event('M');
    for (U j=0;j<19;++j) {
        Check(values[j]==0);
        values[j]=trial*8863+135*j;
    }
}
inline bool Set(const U* values) {
    Event('R');
    for (U j=0;j<19;++j) {
        auto v=trial*8863+135*j;
        if (j==2) v=U(-10000);
        if (j==17) v|=0xf0;
        Check(values[j]==v);
    }
    return mode!=7;
}
inline void Log(const char* text) {
    Check(!std::strcmp(text,"CRI FMOD: unable to set wet/dry mix on Steam Voice "));
    Event('L');
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random rng{0xb35470};
    std::vector<unsigned char> in(0x80080),out(in.size());
    for (auto& x:in) x=static_cast<unsigned char>(rng.Next());
    for (trial=0;trial<count;++trial) {
        mode=trial%11;
        {
            Driver driver;
            auto read=[&](U bytes,bool callback) {
                auto* target=out.data()+1;
                std::fill_n(out.begin(),bytes+2,0xa5);
                driver.Read(target,bytes,callback);
                Check(out[0]==0xa5 && out[bytes+1]==0xa5);
                if (bytes&1) Check(out[bytes]==0xa5);
                U hash=0x811c9dc5;
                for (U j=0;j<bytes;++j) hash=(hash^target[j])*16777619;
                floats::Print(hash);
            };
            read(17,true);
            for (U i=0;i<9;++i) {
                auto start=1+rng.Next()%21;
                U n=i==6?0x40011:i==7?0x80020:rng.Next()%6000;
                driver.Write(in.data()+start,n);
                read(i==7?0x80040:rng.Next()%6088,i%2);
            }
            read(0,true);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace voicebuffer
