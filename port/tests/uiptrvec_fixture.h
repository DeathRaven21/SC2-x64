#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
namespace uiptrvec {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Values {
    U objects[40];
    U* entries[48];
    explicit Values(U n) {
        for (U i=0;i<40;++i) objects[i]=100+i;
        for (U i=0;i<48;++i)
            entries[i]=(n+i)%7 ? &objects[(n+i*13)%40]:nullptr;
    }
    static void Show(U* value) { std::printf(" %u",value?*value:0); }
};
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Values values(i);
        T d(i);
        std::printf("%u",i);
        d.Reserve(i%19);
        U count=i%26;
        d.Insert(0,values.entries,count);
        d.Print();
        U add=(i/7)%21;
        d.Insert(i%(count+1),values.entries+4,add);
        d.Print();
        d.Reset();
        d.Print();
        d.Insert(0,values.entries+10,i%4);
        d.Print();
        d.Reset();
        d.Print();
        d.Copy(values.entries,count,add);
        std::puts("");
    }
    return 0;
}
} // namespace uiptrvec
