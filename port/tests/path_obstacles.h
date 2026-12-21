#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <utility>
namespace pathstamp {
using U=std::uint32_t;
using B=std::uint8_t;
constexpr U width=25,height=19,layers=3;
struct Cost {
    B data[layers][width*height]{};
    U Hash() const {
        U hash=1;
        for (auto& layer:data)
            for (B b:layer) hash=(hash^b)*16777619u;
        return hash;
    }
    void Fill(U i) {
        for (auto& layer:data)
            for (auto& b:layer) { i=i*1664525u+1013904223u; b=B(i>>16); }
    }
};
inline U Pos(int x,int z) { return std::uint16_t(x)|(U(std::uint16_t(z))<<16); }
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    for (U i=0,n=argc>1 ? U(std::atoi(argv[1])):512;i<n;++i) {
        d.Fill(i);
        U initial=d.Hash();
        std::printf("%u %x",i,initial);
        auto show=[&](bool result) { std::printf(" %d:%u:%x",result,U(d.Count()),d.Hash()); };
        U x=1+i%5,z=1+(i*3)%4;
        U w=i%11,h=(i*7)%12;
        std::vector<B> stamp;
        if (i%5!=0) {
            stamp.resize(w*h);
            for (U j=0;j<stamp.size();++j) stamp[j]=(j+i)%4 ? B(i+j*17):B(0);
        }
        U sites[]{Pos(x,z),Pos(x+2,z+1),Pos(x+1,z+3),Pos(x+5,z+2)};
        if (i&2) {
            std::swap(sites[0],sites[2]);
            std::swap(sites[1],sites[3]);
        }
        for (U j=0;j<4;++j) show(d.Add(sites[j],w,h,stamp,(i+j)&1));
        show(d.Add(Pos(i%2 ? 0:-1,2),w,h,stamp,i&1));
        show(d.Add(Pos(2,i%4 ? 0:height),w,h,stamp,i&1));
        show(d.Contains(sites[i%4]));
        show(d.Contains(Pos(24,18)));
        show(d.Restore(sites[i%4],i%layers));
        show(d.Remove(Pos(22,16)));
        if (i%8==2) d.Discard();
        for (U j=0;j<4;++j) show(d.Remove(sites[i%2 ? 3-j:j]));
        show(d.Remove(sites[0]));
        if (d.Count() || (i%2 && d.Hash()!=initial)) std::abort();
        std::puts("");
    }
    return 0;
}
} // namespace pathstamp
