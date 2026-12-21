#pragma once
#include "sticollections_fixture.h"
#include "stistrings_fixture.h"

namespace stivar {
using anires::U;
using anires::Check;
struct Fields {
    float vec[3]{1,1,1};
    int i18=0;
    float f1c[3]{};
    float pose[2][7]{{1},{1}};
    float f60=1,f64=1;
    U id=0xf0000000u;
    int visibility=2,layer=0;
    U words[8]{};
    int i110=0;
    bool flags[7]{false,false,false,false,false,true,false};
    bool model=false,mesh=false,strings=false;
};
inline Fields Sample(U i) {
    Fields v;
    floats::Random r{i+0x6099c0};
    for (auto& x:v.vec) x=r.Finite();
    v.i18=int(r.Next());
    for (auto& x:v.f1c) x=r.Finite();
    for (auto& a:v.pose) for (auto& x:a) x=r.Finite();
    v.f60=r.Finite();
    v.f64=r.Finite();
    v.id=r.Next();
    v.visibility=1<<(i%3);
    constexpr int layers[]{0,1,2,4,8,16,127};
    v.layer=layers[i%7];
    for (auto& x:v.words) x=r.Next();
    v.i110=int(r.Next());
    for (int k=0;k<7;++k) v.flags[k]=bool(i&(1u<<k));
    v.model=i%4!=1;
    v.mesh=bool(i&1);
    v.strings=i%5!=2;
    return v;
}
inline void VerifyFields(const Fields& v,const Fields& x) {
    Check(!std::memcmp(v.vec,x.vec,sizeof v.vec) && v.i18==x.i18);
    Check(!std::memcmp(v.f1c,x.f1c,sizeof v.f1c) && !std::memcmp(v.pose,x.pose,sizeof v.pose));
    Check(floats::Bits(v.f60)==floats::Bits(x.f60) && floats::Bits(v.f64)==floats::Bits(x.f64));
    Check(v.id==x.id && v.visibility==x.visibility && v.layer==x.layer);
    Check(!std::memcmp(v.words,x.words,sizeof v.words) && v.i110==x.i110);
    Check(!std::memcmp(v.flags,x.flags,sizeof v.flags));
    Check(v.model==x.model && v.mesh==x.mesh && v.strings==x.strings);
}
} // namespace stivar
