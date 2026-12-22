#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace markertrees {
using U=std::uint32_t;
inline void Require(bool ok) { if (!ok) std::abort(); }
struct Digest {
    U h=2166136261u;
    void Word(U n) { h=(h^n)*16777619u; }
    void Name(const char* s) { do { Word(static_cast<unsigned char>(*s)); } while (*s++); }
    void Value(const char* name,float x) { U n;std::memcpy(&n,&x,4);Word(n);Name(name); }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        U seed=i+1;
        auto draw=[&] { return seed=seed*1664525u+1013904223u; };
        Digest out;
        for (U j=0;j<32;++j) {
            int k=int((i%4==0 ? j : i%4==1 ? 31-j : draw()>>16)%23)-11;
            auto key=k==0 ? std::string{} : (k%2 ? "Graph":"Graph_rough_terrain_")+std::to_string(k);
            auto value=(j%2 ? "Node_":"Long_default_marker_name_")+std::to_string(j);
            host.Put(k,key,value,j);
            // Copy a populated pair with a new key, or reuse an existing key.
            // Both the hint and the source can alias this same map.
            if (j%3!=0) host.Copy(k,key,j%3==1,draw()>>16);
            if (j%5==0) host.Snapshot(out);
        }
        host.Snapshot(out);
        while (host.Count()>i%5) {
            host.Erase((draw()>>8)%host.Count());
            host.Snapshot(out);
        }
        std::printf("%08x\n",out.h);
    }
    return 0;
}
} // namespace markertrees
