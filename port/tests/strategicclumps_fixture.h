#pragma once
#include "selectionbuckets_fixture.h"
#include <cstring>

namespace strategicclumps {
using selectionbuckets::Check;
using selectionbuckets::Put;
using selectionbuckets::U;
using selectionbuckets::targets;

template<class Host> void Dump(Host& host) {
    selectionbuckets::Dump(host);
    host.Layout();
    std::putchar('|');
}
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):4096;
    for (U i=0;i<count;++i) {
        Host h;
        if (i&1) h.Reserve(11);
        Dump(h);
        for (U k=0;k<5;++k) h.Add(31*i+k+1,((i>>(2*k))|1u<<k)&31);
        Dump(h);
        h.Insert(i%6,(i/6)%5);
        h.Insert((i/11)%7,(i/77)%6);
        Dump(h);
        h.Expire(0);
        if (i&32) h.Expire(3);
        if (i&64) h.Expire(4);
        Dump(h);
        h.Insert((i/17)%8,(i/23)%7);
        h.Erase(1,1);
        if (i&128) h.Erase(2,5);
        Dump(h);
        h.Copy((i/31)%(h.Size()-2));
        Dump(h);
        h.Erase(0,(i&3)+1);
        Dump(h);
        h.Clear();
        Dump(h);
        h.Add(i+11,31);
        h.Add(i+12,3);
        h.Add(i+13,19);
        Dump(h);
        h.Release();
        std::putchar('\n');
    }
    return 0;
}
} // namespace strategicclumps
