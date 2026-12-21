#pragma once
#include "float_fixture.h"
#include <vector>

namespace fields {
inline int Run(int argc,char** argv) {
    const int n=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random rng{0xb5c6e0};
    const char* names[]{"","x","Y","Xe","X","X0","Zed","xe","\x80","\xff","Renamed","RenamedOld"};
    for (int i=0;i<n;++i) {
        const unsigned count=i<64 ? unsigned(i) : rng.Next()%768;
        Type type;
        auto& data=type.mFields;
        for (unsigned j=0;j<count;++j) {
            const unsigned k=i%7==6 ? 2 : (i%7==5 ? j%12 : rng.Next()%12);
            data.push_back({names[k],nullptr,int(j),int(count-j),names[11-k]});
        }
        const auto before=data;
        type.Finish();
        std::printf("%u",count);
        const char* last="";
        for (const auto& f:data) {
            if (std::strcmp(last,f.mName)>0 || unsigned(f.mOffset)>=count) return 3;
            const auto& old=before[f.mOffset];
            if (f.mName!=old.mName || f.mDesc!=old.mDesc || f.mV!=old.mV) return 4;
            last=f.mName;
            std::printf(" %d",f.mOffset);
        }
        std::puts("");
    }
    return 0;
}
} // namespace fields
