#pragma once
#include "projlaunch_fixture.h"

namespace projlaunch {
struct Shot {
    float speed,spread,limit,muzzle,randomness,reduce,lifetime,multiplier;
    int bone,salvo;
    bool fixed,aim,invalid,listen;
    explicit Shot(const Sample& sample) {
        U i=sample.index;
        floats::Random r{i+0x7df8e0u};
        auto real=[&]() { return (int(r.Next()%1025)-128)*.0625f; };
        speed=real();spread=i%6?real():0.f;
        limit=real();muzzle=i%7?real():0.f;
        randomness=i%5?real():0.f;reduce=real();
        lifetime=i%4?real():0.f;
        multiplier=i%3?0.f:real();
        bone=int(i%5)-2;salvo=int(i%9)+1;
        fixed=r.Next()&1;aim=r.Next()&1;invalid=r.Next()&1;listen=r.Next()&1;
    }
};
} // namespace projlaunch