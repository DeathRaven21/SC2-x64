#pragma once
#include "path_search.h"
#include <fcntl.h>
#include <io.h>

namespace navcrop {
using namespace pathsearch;
inline void Out(U n) { std::fwrite(&n,sizeof n,1,stdout); }
inline void GridData(U dimensions,U origin,const B* data,U size,U flags,bool full) {
    Out(dimensions);Out(origin);Out(size);Out(flags);Out(full);
    std::fwrite(data,1,size,stdout);
}
template<class T> int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        Input d(i);
        d.origin=i%7==1 ? Point(1,1):Point(0,0);
        d.low=Point(1+d.Next()%17,1+d.Next()%13);
        d.high=Point(d.low.x+1+d.Next()%5,d.low.z+d.Next()%5);
        Out(i);
        T t(d);
        if (d.origin.x) t.Line(d.low,d.high);
        else t.Line(d.a,d.b);
        t.Crop(i%4,d.a,d.b,d.Next()%7);
        t.Dump();
        // Repeat from the full source, sometimes with a two-cell border only.
        t.Crop((i+1)%4,d.high,d.low,i%3);
        t.Dump();
        t.Goal(i%2 ? d.low : Point(22,18));
        t.Dump();
    }
    return 0;
}
} // namespace navcrop
