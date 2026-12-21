#pragma once
#include "float_fixture.h"
#include "aniresource_fixture.h"
#include <string>

namespace animmap {
using anires::Check;
using anires::U;
inline void TraceKey(char kind,const std::string& id) {
    std::printf("%c%s ",kind,id.c_str());
}
inline const char* labels[]={"death_normal","walk","death_fast","DEATH_NORMAL","attack","x","land","absent"};
inline const char* assets[]={"Dir\\Pack","DIR/raw","MISSING","animations\\A\\Long_Name\\Pack","dir/other","unknown"};
inline bool IsPack(const std::string& key) {
    return key=="dir/pack" || key=="animations/a/long_name/pack";
}
inline U Raw(const std::string& key) { return key=="dir/raw"?1:key=="dir/other"?2:0; }

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Driver d(i);
        floats::Random rnd{i+0xf487};
        for (U k=0;k<7;++k) d.Declare(labels[(k+i)%7]);
        for (U k=0;k<40;++k) {
            U layer=rnd.Next()%2;
            const char* key=labels[rnd.Next()%8];
            if (k==10 || k==31) d.All(layer);
            else if (k%7==6) d.Clear(key,layer);
            else if (k%9==5) d.Declare(labels[i%7]);
            else d.Bind(key,assets[rnd.Next()%6],layer);
            d.Trace(key);
        }
        for (auto name:labels) d.Trace(name);
        std::puts("");
    }
    return 0;
}
} // namespace animmap
