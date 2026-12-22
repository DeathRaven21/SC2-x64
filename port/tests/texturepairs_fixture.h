#pragma once
#include "worldtextures_fixture.h"
#include <utility>

namespace worldtextures {
using Pair=std::pair<std::string,std::string>;
inline Pair Sample(U id) { return {Name(id%24),Path(id)}; }
template<class Driver> int Pairs(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xa987d0};
    for (trial=0;trial<count;++trial) {
        Driver entries;
        std::printf("%u",trial);
        for (U j=0;j<38;++j) {
            U size=entries.Size(),pos=random.Next()%(size+1);
            if (size && (j%3==0)) entries.InsertAlias(pos,random.Next()%size);
            else entries.Insert(pos,Sample(random.Next()%80));
            if (j%9==8) {
                entries.Trace();
                U start=random.Next()%(entries.Size()+1);
                entries.Erase(start,start+random.Next()%(entries.Size()+1-start));
                entries.Trace();
            }
        }
        entries.Copies(Sample(trial+17));
        entries.Trace();
        std::putchar('\n');
    }
    return 0;
}
} // namespace worldtextures
