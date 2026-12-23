#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>

namespace selectionbuckets {
using U=std::uint32_t;
constexpr U targets=5;
inline void Check(bool pass) { if (!pass) std::abort(); }
inline void Put(U value) { std::printf("%x ",value); }

// Record logical identity, liveness and the order of weak links, independent
// of the host pointer size and the tree's balancing decisions.
template<class Host>
void Dump(Host& host) {
    Put(host.Size());
    Put(host.Capacity());
    for (U row=0;row<host.Size();++row) Put(host.Row(row));
    for (U i=0;i<targets;++i) {
        U seen=0;
        for (auto link=host.Head(i);link;link=host.Next(link)) {
            U row=0;
            while (row<host.Size() && link!=host.Link(row,i)) ++row;
            Check(row<host.Size() && !(seen&(1u<<row)));
            seen|=1u<<row;
            Put(row+1);
        }
        Put(0);
        for (U row=0;row<host.Size();++row)
            Check(bool(seen&(1u<<row))==bool(host.Row(row)&(0x100u<<i)));
    }
    std::putchar('|');
}

template<class Host>
int Run(int argc,char** argv) {
    U count=argc>1 ? std::strtoul(argv[1],nullptr,10) : 4096;
    for (U n=0;n<count;++n) {
        Host h;
        h.Hits(n%5,(n/5)%4);
        if (n&1) h.Reserve(10);
        h.Resize(3);
        for (U i=0;i<targets;++i)
            if ((n>>(2*i))%4!=3) h.Add((n>>(2*i))%4,i);
        h.Add(0,0);
        h.Add(0,0);
        h.Add(1,2);
        h.Add(2,3);
        Dump(h);
        h.Copy(n%3,(n/3)%3);
        h.Insert(1,3,n%3);
        Dump(h);
        h.Erase(1,4);
        h.Insert(n%4,1,(n/4)%3);
        h.Insert(3,2,3);
        h.Insert(1,0,2);
        h.Erase(2,2);
        Dump(h);
        h.Expire(0);
        if (n&256) h.Expire(2);
        if (n&512) h.Expire(3);
        if (n&1024) h.Expire(4);
        if (n&2048) h.Expire(1);
        Put(h.First());
        Dump(h);
        if (n&2) h.Copy(1,4);
        if (n&8) h.Erase(0,2);
        if (n&16) h.Insert(1,1,2);
        Dump(h);
        h.Resize(4);
        h.Resize(7);
        h.Resize(9);
        h.Resize(10);
        h.Add(9,0);
        if (n&4) h.Resize(0);
        Dump(h);
        h.Release(n&8);
        std::putchar('\n');
    }
    return 0;
}
} // namespace selectionbuckets
