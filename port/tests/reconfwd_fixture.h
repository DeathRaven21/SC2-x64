#pragma once
#include "simarmy_fixture.h"

namespace reconfwd {
using simarmy::Require;
using simarmy::U;
constexpr U pairs=64;
inline U Blip(U i,U j) { return (i+j*13+(i>>4))%4; }
inline U Map(U i,U j) { return (i*7+j+(j>>3))%3; }
inline U Value(U i,U j) { return i*0xf1b59ce7u+j*0xaa574171u; }

template<class Host> void CheckTypes(Host& h,U i) {
    h.CheckRefs(i);
    for (U j=0;j<=i%51;++j) {
        h.Sync((i+j)%3,Value(i,j));
        if (j%16==0 || j==i%51) h.ShowSync();
    }
}
} // namespace reconfwd
