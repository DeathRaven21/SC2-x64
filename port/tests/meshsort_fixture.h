#pragma once
#include <string>

namespace abilityvec {
// Force both heap budgets as well as ordinary partitions, keeping an
// independent tag in each record to observe the order of equal indices.
template<class Ops> void SortCases(U n) {
    U rng=0x572410;
    for (U i=0;i<n;++i) {
        U count=i%9==0 ? 32 : i%9==1 ? 33 : i%9==2 ? 41 : 42+(i*7)%57;
        Ops data(count);
        for (U j=0;j<count;++j) {
            rng=rng*1664525u+1013904223u;
            int key=i%11==0 ? 1 : int((rng>>16)%7)-3;
            data.Set(j,key,"long material name "+std::to_string(j));
        }
        int budget=i%4==0 ? 0 : i%4==1 ? 1 : int(count);
        data.Sort(budget,i%4==3);
        for (U j=0;j<count;++j) data.Print(j);
        std::putchar('\n');
    }
}
} // namespace abilityvec
