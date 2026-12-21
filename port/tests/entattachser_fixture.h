#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace records {
using anires::U;
using anires::Check;

inline U Count(U i) { return i*11%19; }
inline U Target(U i,U j) { return (i*17+j*5+j/7)%3; }
struct Sample {
    int parentBone,bone;
    float offset[7],poses[25][7];
    U index;
    explicit Sample(U i) : parentBone(int(i%23)-1),bone(int(i%19)-1),index(i%25) {
        U state=i;
        auto next=[&](){ state=state*1664525+1013904223;return float(int(state%8193)-4096)/16; };
        for (auto& f:offset) f=next();
        for (auto& t:poses) for (auto& f:t) f=next();
    }
    void Expect(const void* history,U n) const {
        Check(n==index && !std::memcmp(history,poses,sizeof poses));
    }
    void Expect(const void* pose,int p,int b) const {
        Check(p==parentBone && b==bone && !std::memcmp(pose,offset,sizeof offset));
    }
};
inline void Default(const void* p,U index) {
    float expected[25][7]{};
    for (auto& pose:expected) pose[0]=1;
    Check(!index && !std::memcmp(p,expected,sizeof expected));
}
} // namespace records
