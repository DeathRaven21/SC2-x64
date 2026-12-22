#pragma once
#include "driverinput_fixture.h"

namespace camcopies {
using namespace driverinput;
using floats::Print;
template<class View> void ShowCopy(const View& v) {
    Show(v);
    Print(v.width);Print(v.origin);
    for (auto* frustum:{&v.local,&v.world})
        for (auto* vec:{&frustum->equations,&frustum->positive,&frustum->negative}) {
            Print(U(vec->mEnd-vec->mStart));
            if (vec->mEnd!=vec->mStart) Print(vec->mStart[0]);
        }
}
template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Host h;
        Sample s(i);
        floats::Random rng{i+0x9c71f0};
        Print(i);
        const U count=i%19;
        for (U j=0;j<count;++j) {
            typename Host::View view;
            Configure(view,j,s,(j+i)%4);
            view.world.Rebuild();
            view.local.Rebuild();
            view.origin.x=floats::FromBits(0x7f801231+i);
            U at=j%3==0?j:rng.Next()%(j+1);
            U source=j && (rng.Next()&1) ? rng.Next()%j : j;
            h.Insert(view,j,at,source);
        }
        h.Report(count,i);
        std::puts("");
    }
    return 0;
}
} // namespace camcopies
