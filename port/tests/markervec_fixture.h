#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace markervec {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline float Float(U u) { float f;std::memcpy(&f,&u,4);return f; }
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
struct Digest {
    U h=2166136261u;
    void Word(U u) { h=(h^u)*16777619u; }
    void Value(float x,float y,float z,const char* name) {
        Word(Bits(x));Word(Bits(y));Word(Bits(z));
        do { Word(static_cast<unsigned char>(*name)); } while (*name++);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        U seed=i;
        auto draw=[&] { return (seed=seed*1664525u+1013904223u)>>8; };
        Host host;
        Digest out;
        for (U j=0;j<24;++j) {
            U pos=j%3 ? draw()%(j+1):j;
            host.Work(out,pos,draw()%24);
        }
        U count=3+draw()%21;
        for (U j=0;j<count;++j) {
            auto name=j%3 ? "Marker_"+std::to_string(j) : std::string(18+j,'X');
            auto x=j==2 && i%4==0 ? Float(0x7f812345) : float(j);
            auto y=j==1 ? Float(0x80000000) : float(i);
            host.Add(out,x,y,-x,name.c_str());
        }
        host.Snapshot(out);
        // Assign into an empty, smaller or larger destination, then self-assign.
        host.Assign(i%3==1 ? count+1 : i%3==2 ? 1 : 0);
        if (i%2) host.Reserve(count+16);
        for (U j=0;j<3;++j) {
            U pos=j==0 ? count : j==1 ? 0 : draw()%(count+1);
            U copies=draw()%8;
            host.Insert(pos,copies,draw()%count);
            count+=copies;
            host.Snapshot(out);
        }
        for (U j=0;j<3;++j) {
            U pos=draw()%(count+1),take=draw()%(count-pos+1);
            host.Erase(pos,take);
            count-=take;
            host.Snapshot(out);
        }
        host.Swap();
        host.Snapshot(out);
        host.Cleanup();
        host.Snapshot(out);
        std::printf("%08x\n",out.h);
    }
    return 0;
}
} // namespace markervec
