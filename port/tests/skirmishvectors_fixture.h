#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace skirmishvectors {
using U=unsigned;
inline void Check(bool condition) { if (!condition) std::abort(); }
inline std::string Field(U seed,U number) {
    constexpr U lengths[]={0,1,3,14,15,16,17,27,42};
    return std::string(lengths[(seed+number*5)%9],char('A'+(seed+number*7)%26));
}
inline std::string Row(U a,U b,U c) {
    return std::to_string(a)+"/"+std::to_string(b)+"/"+std::to_string(c);
}
inline std::string Extent(U size,U capacity) {
    return " "+std::to_string(size)+"/"+std::to_string(capacity);
}

template<class Client> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        Client view;
        U seed=i;
        auto next=[&] { seed=seed*1664525+1013904223;return seed>>11; };
        U countRows=next()%10;
        for (U j=0;j<countRows;++j) {
            view.Begin(next());
            U n=next()%10;
            for (U k=0;k<n;++k) {
                U at=k%3?next()%(k+1):k;
                view.Choice(at,next());
            }
            if (n && j%3==2) {
                U at=next()%(n+1);
                view.CloneChoice(at,next()%n);
            }
            view.Add(j%2?next()%(j+1):j);
        }
        U size=view.Size();
        if (size) {
            U from=next()%size;
            view.Clone(next()%(size+1),from);
            ++size;
            U to=next()%size;
            view.Assign(to,next()%size);
            view.Assign(from,from);
        }
        view.Trace();
        U a=next()%(size+1),b=next()%(size+1);
        if (a>b) std::swap(a,b);
        if (i%5==1) a=0;
        if (i%7==1) b=size;
        view.Erase(a,b);
        view.Trace();
        std::putchar('\n');
    }
    Client::Limits();
    return 0;
}
} // namespace skirmishvectors
