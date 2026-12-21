#pragma once
#include "float_fixture.h"

namespace weaponlayers {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Driver> int Run(int n) {
    floats::Random source{0x5a7940};
    for (int first=0;first<n;first+=227) {
        Driver d(first/227);
        for (int i=first;i<first+227 && i<n;++i) {
            U key=source.Next()%128,info=source.Next()%128;
            if (i%97==96) d.Clear();
            else if (i%17==16) d.Remove(key,key+info%32);
            else if (i%4==3) d.Remove(key,key+1);
            else d.Set(key,info);
            d.Trace(key);
            std::puts("");
        }
    }
    return 0;
}
} // namespace weaponlayers
