#pragma once
#include "entityhull_fixture.h"

namespace contacts {
using namespace hull;
template<class D> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        D d;
        U count=0;
        auto add=[&](U pos,U len,U from,bool alias) {
            d.Insert(pos,len,from,alias,i+count);
            count+=len;
            d.Print();
        };
        add(0,i%9,0,false);
        if (count) add(i%count,(i/7)%(count+1),0,true);
        add(count,1,0,false);
        add(0,i%6,0,false);
        add(count/2,1,i%count,true);
        add(count/3,17+i%9,0,false);
        add(count-1,3,1,true);
        add(0,count-1,1,true);
        d.Reset();d.Print();
        add(0,2,0,false);
        d.Reset();d.Print();
        std::putchar('\n');
    }
    return 0;
}
} // namespace contacts
