#pragma once
#include "stientityinfo_fixture.h"

namespace stivectors {
using anires::Check;
using anires::U;
using stiinfo::Values;

inline U Count(U i) {
    constexpr U n[]{2,0,1,5,2,1,9,0,3,7,6,1};
    return n[i%12];
}
inline Values Sample(U i,U index) { return stiinfo::Generate(i*16+index); }
inline Values Default() {
    Values v{};
    v.attach=0xf0000000u;
    v.index1=v.index=~0u;
    v.pose[0]=v.f0=v.phase=1;
    v.b0=v.enabled=true;
    return v;
}

inline void Verify(const Values& v,U attach,bool mesh,const void* pose,U index0,U index1,
                   float f0,float f1,bool b0,bool b1,const float* uv,U index,
                   bool animation,U id,U tick,float rate,bool looping) {
    Check(attach==v.attach && mesh==v.mesh && std::memcmp(pose,v.pose,sizeof v.pose)==0);
    Check(index0==v.index0 && index1==v.index1 && b0==v.b0 && b1==v.b1);
    Check(floats::Bits(f0)==floats::Bits(v.f0) && floats::Bits(f1)==floats::Bits(v.f1));
    Check(!std::memcmp(uv,v.uv,sizeof v.uv) && index==v.index);
    Check(animation==v.animation && id==v.track0 && tick==v.track1);
    Check(floats::Bits(rate)==floats::Bits(v.phase) && looping==v.enabled);
}

template<class Driver,class V,class Resource>
void Prepare(Driver& d,V& v,const Resource& resource,U i) {
    d.Resize(v,0,i);
    d.Resize(v,1,i);
    d.Expect(v,0,Default());
    d.Assign(v,0,Sample(i,0),resource);
    d.Resize(v,Count(i),i);
    for (U k=0;k<Count(i);++k) {
        d.Expect(v,k,k ? Default():Sample(i,k));
        if (k) d.Assign(v,k,Sample(i,k),resource);
    }
    d.Verify(v,i);
}
} // namespace stivectors
