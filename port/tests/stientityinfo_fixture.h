#pragma once
#include "aniresource_fixture.h"
#include "sca_fixture.h"
#include <array>

namespace stiinfo {
using anires::Check;
using anires::U;

// Scalar snapshot shared by both layouts. The three reference slots are
// normalized to presence bits after checking the original identities.
struct Values {
    U entity,blueprint,word,flag,attach;
    U mesh;
    float pose[7];
    U index0,index1;
    float f0,f1;
    bool b0,b1;
    float uv[6];
    U index;
    U animation,track0,track1;
    float phase;
    bool enabled;
    U words[8];
};
inline Values Generate(U i) {
    floats::Random r{i+0x608c50};
    Values v{};
    v.entity=r.Next();
    v.blueprint=(i&1)!=0;
    v.word=r.Next();
    v.flag=r.Next()%2;
    v.attach=r.Next();
    v.mesh=(i&2)!=0;
    for (auto& x:v.pose) x=r.Finite();
    v.index0=r.Next();
    v.index1=r.Next();
    v.f0=r.Finite();
    v.f1=r.Finite();
    v.b0=r.Next()%2;
    v.b1=r.Next()%2;
    for (auto& x:v.uv) x=r.Finite();
    v.index=r.Next();
    v.animation=(i%3)!=1;
    v.track0=r.Next();
    v.track1=r.Next();
    v.phase=r.Finite();
    v.enabled=r.Next()%2;
    for (auto& x:v.words) x=r.Next();
    return v;
}

inline void Validate(U i,const Values& v) {
    auto expected=Generate(i);
    auto scalar=[&](auto a,auto b) { Check(a==b); };
    scalar(v.entity,expected.entity);
    scalar(v.blueprint,expected.blueprint);
    scalar(v.word,expected.word);
    scalar(v.flag,expected.flag);
    scalar(v.attach,expected.attach);
    scalar(v.mesh,expected.mesh);
    for (int k=0;k<7;++k) scalar(floats::Bits(v.pose[k]),floats::Bits(expected.pose[k]));
    scalar(v.index0,expected.index0);
    scalar(v.index1,expected.index1);
    scalar(floats::Bits(v.f0),floats::Bits(expected.f0));
    scalar(floats::Bits(v.f1),floats::Bits(expected.f1));
    scalar(v.b0,expected.b0);
    scalar(v.b1,expected.b1);
    for (int k=0;k<6;++k) scalar(floats::Bits(v.uv[k]),floats::Bits(expected.uv[k]));
    scalar(v.index,expected.index);
    scalar(v.animation,expected.animation);
    scalar(v.track0,expected.track0);
    scalar(v.track1,expected.track1);
    scalar(floats::Bits(v.phase),floats::Bits(expected.phase));
    scalar(v.enabled,expected.enabled);
    for (int k=0;k<8;++k) scalar(v.words[k],expected.words[k]);
    std::printf("%u %08x %08x %08x %u%u%u\n",i,v.entity,v.index0,v.track0,v.blueprint,v.mesh,v.animation);
}
} // namespace stiinfo
