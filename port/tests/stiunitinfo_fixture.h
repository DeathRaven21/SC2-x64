#pragma once
#include "aniresource_fixture.h"
#include "sca_fixture.h"
#include <array>

namespace unitinfo {
using anires::Check;
using anires::U;

inline std::string Name(U i) {
    std::string s((i*11)%64,char('A'+i%26));
    if (i%3==1) s+=std::string("\0name",5);
    return s;
}
struct Sample {
    bool bp,task,enabled,activated,flag,upgrade;
    int activation,cooldown,state,layer;
    float f0,f1,f2;
    std::string name,label;
    explicit Sample(U i) {
        floats::Random r{i+0x614ef0};
        bp=bool(i&1);
        task=i%3!=1;
        enabled=bool(i&2);
        activated=bool(i&4);
        flag=bool(i&8);
        upgrade=i%3==0;
        activation=int(r.Next());
        cooldown=int(r.Next());
        state=i%4;
        layer=int(1u<<(i%5));
        f0=r.Finite();
        f1=r.Finite();
        f2=r.Finite();
        name=Name(i);
        label=Name(i+17);
    }
};

inline bool Rules(U i,U j) { return (i+j)%3!=0; }
inline std::vector<U> Ordinals(U i,U j) {
    std::vector<U> out;
    if ((i+j)%7!=2) {
        U seed=(i*7+j*3)%64;
        out.push_back(seed);
        out.push_back(seed+31);
        if ((i*3+j)%2==0) out.push_back(seed+129);
    }
    return out;
}
inline void CheckCategory(U i,U j,bool hasRules,U first,const U* begin,const U* end) {
    Check(hasRules==Rules(i,j));
    std::vector<U> found;
    for (const U* p=begin;p!=end;++p,++first)
        for (U b=0;b<32;++b) if (*p&(1u<<b)) found.push_back(first*32+b);
    Check(found==Ordinals(i,j));
}
inline void CheckWeapon(U i,int layer,float x,float y,float z,bool flag) {
    Sample s(i);
    Check(s.layer==layer && s.flag==flag);
    Check(floats::Bits(x)==floats::Bits(s.f0) && floats::Bits(y)==floats::Bits(s.f1));
    Check(floats::Bits(z)==floats::Bits(s.f2));
}
inline void CheckAbility(U i,bool bp,int activation,int cooldown,int state,bool enabled,
                         bool activated,const std::string& name,bool task) {
    Sample s(i);
    Check(bp==s.bp && activation==s.activation && cooldown==s.cooldown && state==s.state);
    Check(enabled==s.enabled && activated==s.activated && name==s.name && task==s.task);
}
inline void CheckUpgrade(U i,bool flag,const std::string& name) {
    Sample s(i);
    Check(flag==s.upgrade && name==s.label);
}
} // namespace unitinfo
