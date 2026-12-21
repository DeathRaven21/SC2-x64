#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace shieldtypes {
using anires::Check;
using anires::U;

inline U Count(U i) { return i%13==12 ? 40 : (i*7)%9; }

struct Sample {
    float rotation[4];
    U ornament,tick;
    bool active,mesh;
    Sample(U i,U j) {
        U n=(i*1009u+j)*0xbaf1ea71u;
        for (auto& r:rotation) {
            n=n*1664525u+1013904223u;
            r=float(int(n%257)-128)*.0078125f;
        }
        ornament=i%3?n:0;
        tick=i%5?~n:~0u;
        active=(n&64u)!=0;
        mesh=(n&8u)!=0;
    }
    void Expect(const void* q,U id,U t,bool on,bool exists) const {
        Check(!std::memcmp(q,rotation,sizeof rotation));
        Check(id==ornament && t==tick && on==active && exists==mesh);
    }
};
} // namespace shieldtypes
