#pragma once
#include "fx_instance.h"
#include "fx_vectors.h"
#include "unit_runtime.h"
#include "../fxbase_fixture.h"

namespace fxbase {
using namespace bvser32;

inline void Setup() {
    fxinstance::Setup();
    fxvectors::Setup();
    unit32::RegisterUnits(false,false,false);
    for (U f:{0x51c3f0,0x51c5f0,0x1067040,0x10670a0,0x1067310,0x1067060,0x10670c0,
              0x1067330,0x1067290,0x10672b0,0x764310,0x10780a0,0x10780c0,
              0x10772c0,0x10772e0}) Call(f);
}
inline void Finish() {
    for (U f:{0x10abc20,0x10abbc0,0x10ac960,0x10ac900,0x10acb70,0x109c880,0x109c820}) Call(f);
    fxvectors::Finish();
    fxinstance::Finish();
}
struct Scene : fxinstance::Script {
    unit32::Unit unit;
    unit32::Entity plain;
    U Parent(U id) { return id==1 ? unit.Entity():id==2 ? plain.Obj():0; }
    template<class A> void Begin(A& a,bool read) {
        Bind(a);
        U actor[]{unit.Obj(),Lookup(0x1541984)},entity[]{plain.Obj(),Lookup(0x1543018)};
        for (auto* ref:{actor,entity}) {
            if (read) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        }
    }
    void SetLink(U p,Record d) {
        Call(0x664000,{p,Parent(d.Parent())});
        Word(p+8)=U(d.ParentBone());
        Word(p+12)=U(d.Bone());
        d.Fill(reinterpret_cast<void*>(p+16),7);
    }
    void CheckLink(U p,Record d) {
        Check((Word(p)?Word(p)-4:0)==Parent(d.Parent()));
        Check(Word(p+8)==U(d.ParentBone()) && Word(p+12)==U(d.Bone()));
        d.Verify(reinterpret_cast<void*>(p+16),7);
    }
    void SetBase(U p,Record d) {
        Word(p+0x3c)=d.Managed()?manager:0;
        Word(p+0x40)=U(d.Army());
        fxvectors::Assign(p+0x48,p+0xc0,{d.i});
        SetLink(p+0x120,d);
        Word(p+0x14c)=d.Attached();
        d.Fill(reinterpret_cast<void*>(p+0xe0),16);
    }
    void CheckBase(U p,Record d) {
        CheckTable(p,d.i,d.Scripted());
        Check(Word(p+0x3c)==(d.Managed()?manager:0) && Word(p+0x40)==U(d.Army()));
        fxvectors::Verify(p+0x48,p+0xc0,{d.i});
        CheckLink(p+0x120,d);
        Check((Word(p+0x14c)&255)==U(d.Attached()));
        d.Verify(reinterpret_cast<void*>(p+0xe0),16);
    }
};
} // namespace fxbase
