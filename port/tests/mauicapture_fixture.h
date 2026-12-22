#pragma once
#include "maui_host.h"

namespace mauitest {
template<class Host> int CaptureCases(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):512;
    Host host;
    host.Weak();
    auto print=[&](){
        std::printf("%u/%u",host.Size(),host.Capacity());
        Check(host.Any()==bool(host.Size()));
        for (U i=0;i<host.Size();++i) std::printf("%u",host.Owner(i));
        for (U id=1;id<=3;++id) {
            std::putchar(':');
            host.Chain(id);
        }
        std::putchar(' ');
    };
    for (U i=0;i<n;++i) {
        U v=i*0x1f353d9bu+13;
        auto next=[&]() { v=v*1664525u+1013904223u;return v>>12; };
        Check(!host.Any() && !host.Current());
        const U count=5+next()%38;
        for (U k=0;k<count;++k) {
            auto id=1+next()%3;
            if (k%4) host.Add(id);
            else host.Insert(k ? next()%(k+1):0,id);
        }
        print();
        auto middle=next()%count;
        host.Erase(middle,1);
        U start=next()%(count-1);
        host.Erase(start,next()%(count-start));
        host.Remove(1+next()%3);
        host.Remove(0);
        print();
        while (host.Any()) {
            auto id=host.Current();
            std::printf("%u",id);
            Check(id!=0);
            host.Remove(id);
        }
        host.Add(0);
        Check(host.Any() && !host.Current() && !host.Any());
        // Indices 0 and 2 are recorded before either erase. The second
        // erase takes the fourth original entry, leaving [1,null,3].
        for (U id:{0,1,0,2,3}) host.Add(id);
        Check(host.Current()==3);
        print();
        host.Remove(3);
        Check(host.Current()==1);
        print();
        host.Clear();
        print();
        std::putchar('\n');
    }
    return 0;
}
} // namespace mauitest
