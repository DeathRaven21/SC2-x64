#pragma once
#include "float_fixture.h"
#include <cmath>

namespace weaponvelocity {
template<class Driver> int Run(int n) {
    floats::Random source{0x5a8920};
    Driver d;
    for (int i=0;i<n;++i) {
        // The interval crosses the 624-word twist boundary for every stream.
        if (i%1031==0) d.Init(i ? source.Next() : 0);
        float base=source.Value(),spread=source.Value(),limit=std::fabs(source.Value());
        float distance=std::fabs(source.Value());
        switch (i%13) {
            case 0: distance=0; break;
            case 1: distance=limit; break;
            case 2: spread=0; break;
            case 3: spread=-0.f; break;
            case 4: limit=0; break;
            case 5: limit=-limit; break;
            case 6: distance=-distance; break;
            case 7: distance=limit/2; break;
            case 8: base=source.Finite(); spread=source.Finite(); break;
            case 9: limit=std::fabs(source.Finite()); distance=std::fabs(source.Finite()); break;
            case 10: distance=floats::FromBits(0x7fc00000); break;
            case 11: base=0; break;
        }
        double speed=d.Draw(base,spread,limit,distance,i%5!=0);
        floats::Print(speed);
        floats::Print(float(speed));
        d.Stream(i%127==0 || i+1==n);
        std::puts("");
    }
    return 0;
}
} // namespace weaponvelocity
