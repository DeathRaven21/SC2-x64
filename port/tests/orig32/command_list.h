#pragma once
#include "blueprint_types.h"
#include "../cmdlist_fixture.h"

namespace cmdlist32 {
using namespace bvser32;
using cmdlist::Check;
inline U command,weak,list;
inline void RegisterList() {
    Redirect();
    for (U fn:{0xb5edb0,0x1066240,0x107cb20,0x107cb40,0x107cb80,0x107cc50,
               0x10709f0,0x107cc70,0x107cc90}) Call(fn);
}
inline void FindList() {
    command=Lookup(0x1541ee4);
    weak=Lookup(0x153fe64);
    list=Lookup(0x1542558);
    Check(Word(command+8)==0x180 && Word(weak+8)==8 && list==0x193a640);
}
inline void EndList() {
    bptest::ReleaseType(list);
    Call(0x10af2e0);
    Call(0x10af370);
}

struct Command {
    U vt=0x137b770,head=0,data[94]{};
    U Addr() const { return P(this); }
};
struct Vector {
    U unused,begin,end,cap;
    U Size() const { return (end-begin)/8; }
    U At(U i) const { U owner=Word(begin+i*8);return owner ? owner-4:0; }
};
struct Immediate {
    U unit;
    Vector values;
    explicit Immediate(U owner=0) { Check(Call(0x794d80,{owner,0,0,0,P(this)})==P(this)); }
    void Push(U command) { Call(0x7f9f00,{},{P(this),command}); }
    ~Immediate() { Call(0x794db0,{P(this)}); }
};
static_assert(sizeof(Command)==0x180 && sizeof(Immediate)==20);

template<class Archive> void Bind(Archive& a,bool reading,U target,U type) {
    U ref[]{target,type};
    if (reading) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
    else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
}
} // namespace cmdlist32
