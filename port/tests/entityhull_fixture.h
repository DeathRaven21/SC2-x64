#pragma once
#include <cstdio>
#include <initializer_list>
#include <cstdint>
#include <cstring>
#include <cstdlib>

namespace hull {
using U=std::uint32_t;
struct Sample { U word[4]; };
struct Shape {
    float extent[3],offset[3];
};
inline void Check(bool condition) { if (!condition) std::abort(); }
inline Sample Generate(U id) {
    Sample s{};
    for (auto& w:s.word) {
        id=id*1664525u+1013904223u;
        w=id;
    }
    s.word[id%4]=(id&0x803fffff)|0x7f800001;
    return s;
}
inline void Show(U count,U capacity,bool local,const void* data) {
    Check(count<=capacity && (!local || capacity==8));
    std::printf(" %u/%u%c",count,capacity,local?'i':'h');
    for (U i=0;i<count;++i) {
        Sample v;
        std::memcpy(&v,static_cast<const char*>(data)+i*16,16);
        for (U w:v.word) std::printf("%08x",w);
    }
}
template<class T> int Run(int argc,char** argv) {
    auto n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        T v;
        U size=i%9;
        v.Resize(size,Generate(i));
        if (size) v.Write(i%size,Generate(i+1));
        v.Print();
        v.Reserve((i/3)%20);
        v.Print();
        v.Resize(10+(i%4),Generate(i+2));
        size=10+(i%4);
        v.Write(2,Generate(i+3));
        v.Write(size-1,Generate(i+4));
        v.Insert(i%(size+1),i%5,i%6);
        size+=i%6;
        v.Print();
        v.Write(size-1,Generate(i+5));
        U first=i%7,last=first+(i*31)%(size+1-first);
        v.Erase(first,last);
        v.Print();
        v.Resize(i%5,Generate(i+6));
        v.Print();
        v.Reset();
        v.Print();
        Shape shape{{float(i%113)*.1f,3.5f,float(i%121)*.25f},
                    {float(int(i%71)-35),-.75f,float(int(i%5)-2)*.1f}};
        for (U kind:{1u,0u,2u,0u,1u}) {
            v.SampleHull(kind,shape);
            v.Print();
        }
        std::puts("");
    }
    return 0;
}
} // namespace hull
