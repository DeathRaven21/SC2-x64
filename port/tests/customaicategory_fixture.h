#pragma once
#include "customaiowners_fixture.h"

namespace customaicategory {
using namespace customaiowners;
inline void Size(U n,U capacity) { std::printf(" [%u/%u]",n,capacity); }
inline void Show(U id) { std::printf(".%u",id); }
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xc3bfe0};
    for (U i=0;i<trials;++i) {
        Probe menu(i);
        std::printf("%u",i);
        const U count=i%18;
        for (U j=0;j<count;++j) {
            U op=random.Next();
            U where=(op&1)?j:op%(j+1);
            if (j && op%7==1) menu.Clone(where,op%j);
            else {
                menu.Start(Item(op),random.Next()%9);
                U n=random.Next()%15;
                for (U k=0;k<n;++k) {
                    U r=random.Next();
                    menu.Push(r%3?k:r%(k+1),r%21);
                }
                menu.Add(where);
            }
            if (j%4==2) menu.Edit(j/2,random.Next()%21);
        }
        if (count>1 && i%2) menu.Assign(count-1,0);
        menu.Trace();
        U a=random.Next()%(count+1),b=random.Next()%(count+1);
        if (a>b) std::swap(a,b);
        menu.Erase(a,b);
        menu.Trace();
        std::puts("");
    }
    Probe::Limits();
    return 0;
}
} // namespace customaicategory