#pragma once
#include "scm_factory.h"
#include "../animarchive_fixture.h"

namespace animarchive {
using namespace ani32;
using ani32::Ref;
using ani32::Word;
using ani32::Slot;
using ani32::Lookup;

// The test's memory-only resource host dispatches both resource factories.
extern "C" __attribute__((used)) U __cdecl AnimationGet(U out,const char* name,U watcher,U type) {
    bool clip=type==0x18d3530;
    input=clip ? &scatest::file : &scmtest::file;
    auto* previous=active;
    active=reinterpret_cast<Factory*>(Word(clip ? 0x18ca4fc : 0x18ca4f8));
    auto result=AniGet(out,name,watcher,type);
    active=previous;
    return result;
}
static __attribute__((naked)) void GetForAnimation() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _AnimationGet\n\taddl $16,%esp\n\tret");
}

struct Registry {
    scm32::Registry models;
    Factory* meshFactory=active;
    U shared,mode,control,sample,fade;
    Registry() {
        active=nullptr;
        for (U f:{0x106a5e0,0x106a600,0x106a630,0x106a670}) Call(f);
        Call(0x5da590);
        Check(active && P(active)==Word(0x18ca4fc));
        Call(0x5da7e0,{0,P(active)});
        Check(active->type==Lookup(0x153b6c0));
        HookJump(0x4d86c0,reinterpret_cast<void*>(GetForAnimation));
        for (U f:{0xb5d550,0x1070200,0x106aea0,0x108efa0,0x108efc0,0x108f000,
                  0x108f020,0x108f040,0x108f080,0x108f0c0,0x108f0e0,0xb661b0}) Call(f);
        shared=Lookup(0x153c668);
        control=Lookup(0x153c648);
        sample=Lookup(0x1574150);
        mode=Lookup(0x1574178);
        fade=Lookup(0x157419c);
        Check(shared==0x19389d0 && control==0x18f26c8 && sample==0x18f2650);
        Check(mode==0x18f2740 && fade==0x18f27b8);
    }
    ~Registry() {
        for (U f:{0x10bf0a0,0x10bf040,0x10bf010,0x10befe0,0x10befd0,0x10bef70,
                  0x10bef40,0x10beee0}) Call(f);
        if (Word(0x19368cc)&1) Call(0x10a29a0);
        Call(0x10a2bb0);
        Call(0x10a7cf0);
        U p=P(active);
        Call(0x5da670,{p});
        Call(0xbbc8a0,{},{p});
        Check(!active);
        for (U f:{0x10a1cf0,0x10a1cc0,0x10a1c60}) Call(f);
        active=meshFactory;
    }
};
inline void LoadClip(Ref& ref) {
    auto name=Name(".sca");
    Check(Call(0x5dabf0,{},{P(&ref),P(name.c_str())})==P(&ref));
    Check(ref.ptr && ref.control && ref.control->strong==1);
}
inline void LoadMesh(Ref& ref) {
    auto name=Name(".scm");
    Check(Call(0x5d9300,{},{P(&ref),P(name.c_str()),0})==P(&ref));
    Check(ref.ptr && ref.control && ref.control->strong==1);
}
struct Control {
    struct Fade { float mValue,mElapsed,mDuration,mStart,mTarget,mPrevious; int mZeroTicks; } mFade;
    Ref mAnimation,mMesh;
    float mSampleTime,mTime,mPreviousTime,mUnknown38,mRate;
    stats32::Vector<int> mUnknown40,mBoneMap;
    int mMode,mId;
    bool mUsePreviousTime,mUnknown69;
    struct Sample { float mFraction,mComplement; U first,second; bool mValid; } mSample;
    void Init() { Check(Call(0xb317c0,{},{P(this)})==P(this)); }
    void Drop() { Call(0xb31870,{},{P(this)}); }
};
static_assert(sizeof(Control)==128 && offsetof(Control,mSample)==0x6c);
} // namespace animarchive
