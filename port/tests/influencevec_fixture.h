#pragma once
#include "influencequery_fixture.h"
#include <algorithm>

namespace influencevec {
using namespace influence;
struct Data {
    S a[10],b[10];
    float decay[10];
    explicit Data(U code) {
        for (U i=0;i<10;++i) {
            a[i]=S(code*7559+i*101);
            b[i]=S(code*8189-i*137);
            decay[i]=float(code%519+i)*.25f;
        }
    }
};
template<class Driver> int Cases(int n) {
    U seed=0x176af983;
    auto next=[&] { seed=seed*1664525+1013904223;return seed; };
    for (int i=0;i<n;++i) {
        Driver d;
        U count=next()%6+2;
        d.Reserve(count+4);
        d.Resize(count);
        for (U j=0;j<count;++j) {
            U code=next();
            d.Fill(j,code,next()%5+1);
        }
        d.Insert(count,0);
        d.Insert(1,count);
        d.Snapshot(count+2);
        d.Shift(count+2);
        d.Resize(count);
        d.Snapshot(count);

        // The location query uses descending order. Its heap root is
        // the smallest key and equal keys may exchange positions.
        std::vector<Sample> v;
        U size=next()%36+1;
        for (U j=0;j<size;++j) {
            Sample s{{float(j),float(i),float(j+1)},S(next()%5),int(next()%11)};
            v.push_back(s);
        }
        std::sort(v.begin(),v.end(),[](Sample a,Sample b) { return a.value<b.value; });
        auto extra=v[0];
        d.Pop(v,extra,0);
        std::reverse(v.begin(),v.end());
        extra.value=7;
        d.Pop(v,extra,U(v.size()));
        d.Summarize(v);
        std::putchar('\n');
    }
    return 0;
}
} // namespace influencevec
