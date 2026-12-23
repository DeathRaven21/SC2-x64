#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace selectionstorage {
using U=std::uint32_t;
constexpr U Units=8,Stride=160;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Label(U id,U field) {
    return ((id+field)%2?"selection_group_name_with_heap_storage_":"g")+std::to_string(id+10*field);
}
inline void Row(U id,U members) { std::printf(" %u/%x",id,members); }
template<class Model> int Run(int argc,char** argv) {
    U seed=0xbe83f0;
    auto random=[&] { seed=seed*1664525+1013904223;return seed>>8; };
    int count=argc>1?std::atoi(argv[1]):512;
    Model::Initialize();
    for (int i=0;i<count;++i) {
        Model test;
        std::printf("%d",i);
        if (i%4==1) test.Reserve(3+random()%27);
        U n=0;
        for (U j=0;j<26;++j) {
            if (n && j%7==4) {
                U first=random()%n,last=first+random()%(n-first+1);
                test.Erase(first,last);
                n-=last-first;
            } else {
                U a=random(),b=random();
                if (n && j%3) test.Clone(a%(n+1),b%n);
                else test.Push(a%Units,b%256);
                ++n;
            }
            Check(test.Size()==n);
            std::printf(" %u",test.Capacity());
        }
        // Subrange copy checks below read through row six.
        while (n<7) { test.Push(n,(1u<<n));++n; }
        test.Dump();
        test.Copies(i);
        test.Erase(0,n);
        Check(!test.Size());
        std::puts("");
    }
    Model::Limits();
    return 0;
}
} // namespace selectionstorage
