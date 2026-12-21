#pragma once
#include "root_plan.h"
#include "../platoonser_fixture.h"

namespace platoon32archive {
using namespace bvser32;
using platoonser::Require;
using platoonser::Sample;
using rootplan32::Stage;
using cmdlist32::Bind;
inline U group,armyType;

inline void Register() {
    rootplan32::Register();
    squad32::CheckHelper(0x18e3e64,0x849090,0x84a1b0,0x849000,0x8496f0,0x849030,0x849060);
    squad32::CheckHelper(0x18e3edc,0x849120,0x849130,0x849140,0x849750,0x849170,0x8491a0);
    for (U f:{0x107ecb0,0x107ecf0,0xb661b0}) Call(f);
    group=Lookup(0x154199c);
    armyType=Lookup(0x1558c08);
    Require(group && armyType && Lookup(0x1534268));
}
inline void Finish() {
    Call(0x10b10f0);
    Call(0x10b10c0);
    rootplan32::Finish();
}
inline U Create(U helper=0x849090) {
    U out[6]{};
    Call(helper,{0,0,0,0,P(out)},{0,0,0,P(out)});
    Require(out[0] && out[1]==group && out[4]==1 && !Word(out[0]+0x100));
    return out[0];
}
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline U Raw(float f) { U n; std::memcpy(&n,&f,4); return n; }
inline U At(U army,U j) { return Word(Word(army+0x2c0)+4*j); }
inline U Add(U army) {
    U& end=Word(army+0x2c4);
    Require(end<Word(army+0x2c8));
    U p=Word(end)=Create();
    end+=4;
    return p;
}

struct References {
    squad32::References refs;
    rootplan32::Context context;
    U base[49]{},item[25]{};
    References() {
        U ref[2]{};
        Call(Word(Lookup(0x1551c98)+0x54),{},{P(ref),P(base)});
        for (U i=0x38;i<=0x44;i+=4) Word(P(base)+i)=0;
        Call(Word(Lookup(0x1551c74)+0x54),{},{P(ref),P(item)});
    }
    ~References() {
        Call(Word(Lookup(0x1551c74)+0x5c),{},{P(item)});
        Call(Word(Lookup(0x1551c98)+0x5c),{},{P(base)});
    }
    template<class A> void BindAll(A& a,U army,Stage& stage,bool read) {
        refs.Bind(P(&a),read);
        context.BindContext(a,read,stage);
        Bind(a,read,P(base),Lookup(0x1551c98));
        Bind(a,read,P(item),Lookup(0x1551c74));
        Bind(a,read,army,armyType);
    }
    void Fill(U p,U army,Stage& stage,const Sample& d) {
        Word(p+0x34)=P(&refs.sim);
        Word(p+0x128)=army;
        refs.Populate(p,{d.i});
        U j=0;
        for (U off:{0x68,0x84,0xa0,0xbc,0xd8,0x134}) squad32::Text(p+off,d.Text(j++));
        Word(p+0xf8)=d.Item()?P(item):0;
        Word(p+0xfc)=d.Base()?P(base):0;
        Word(p+0x104)=d.Value(1);
        Word(p+0x108)=d.Value(2);
        Word(p+0x10c)=Raw(d.Scale(1));
        Word(p+0x110)=Raw(d.Scale(2));
        Word(p+0xf4)=d.Movement();
        j=0;
        for (U off:{0x12c,0x12d,0x12f,0x131,0x132}) Byte(p+off)=d.Flag(j++);
        Byte(p+0x12e)=Byte(p+0x130)=1;
        if (d.Root()) {
            auto task=Word(p+0x100)=rootplan32::Create();
            context.Fill(task,stage,p,P(&refs.sim),{d.i});
        }
    }
    void Verify(U p,U army,Stage& stage,const Sample& d) {
        Require(p && Word(p+0x34)==P(&refs.sim) && Word(p+0x128)==army);
        refs.Verify(p,{d.i});
        U j=0;
        for (U off:{0x68,0x84,0xa0,0xbc,0xd8,0x134}) Require(squad32::Text(p+off)==d.Text(j++));
        Require(Word(p+0xf8)==(d.Item()?P(item):0) && Word(p+0xfc)==(d.Base()?P(base):0));
        Require(Word(p+0x104)==d.Value(1) && Word(p+0x108)==d.Value(2));
        Require(Word(p+0x10c)==Raw(d.Scale(1)) && Word(p+0x110)==Raw(d.Scale(2)));
        Require(Word(p+0xf4)==d.Movement());
        j=0;
        for (U off:{0x12c,0x12d,0x12f,0x131,0x132}) Require(Byte(p+off)==d.Flag(j++));
        Require(!Byte(p+0x12e) && !Byte(p+0x130));
        U task=Word(p+0x100);
        Require(bool(task)==d.Root());
        if (task) context.Verify(task,stage,p,P(&refs.sim),{d.i});
    }
};
} // namespace platoon32archive