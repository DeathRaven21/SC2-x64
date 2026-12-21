#pragma once
#include "aniresource.h"
#include "game_rules.h"
#include "sti_states.h"
#include "../sca_fixture.h"

namespace sti32 {
using anires::Check;
using bvser32::Lookup;
using ani32::Ref;

inline constexpr U descriptors[]={0x153da14,0x153da40,0x153da68,0x153da94,0x153dac0,0x153daf0};
inline constexpr U sizes[]={16,4,52,28,24,32};
inline constexpr U loads[]={0x608da0,0x608f80,0x6091a0,0x609380,0x609570,0x609750};
inline constexpr U saves[]={0x608db0,0x608fd0,0x6091b0,0x609390,0x609580,0x609760};
inline constexpr U ctors[]={0x608dc0,0x608fe0,0x6091c0,0x6093b0,0x609590,0x609780};

struct EntitySetup {
    blueprint32::Spec spec;
    U entity[0x198/4]{},mesh[0x88/4]{};
    U types[6]{},entityRef[2]{},meshRef[2]{};
    EntitySetup() {
        blueprint32::Register();
        rules32::RegisterRules();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        for (U f:{0x1063ec0,0x1063f00,0x10655e0,0x1065600,0x10675d0,0x1067b10,0x1067ff0,0x1068010,
                  0x1068a30,0x1068a10,0x1068de0,0x1068e00,0x1068e20,0x1068e40,0x1068e60,0x1068e90,
                  0x1068ed0,0x1068ef0,0x1068f10,0x1068f30}) Call(f);
        for (U f:{0x51c3f0,0x51c5f0,0x10671e0,0x1067040,0x1067060,0x10670a0,0x10670c0,
                  0x1067310,0x1067330}) Call(f);
        ani32::Setup();
        anires::input=&scatest::file;
        anires::sequence=1;
        scatest::Generate(1);
        for (U f:{0x106a5e0,0x106a600,0x106a630,0x106a670}) Call(f);
        Call(0x5da590);
        Check(ani32::active!=nullptr);
        Call(0x5da7e0,{0,P(ani32::active)});
        Check(ani32::active->type==Lookup(0x153b6c0));
        RegisterStates();
        for (U i=0;i<6;++i) {
            U c=ctors[i];
            constexpr U empty[]{0x608d70,0x608f70,0x609190,0x609370,0x609560,0x609740};
            Call(empty[i]);
            for (U f:{c,c+48,0x609d40+96*i,c+96,0x106b460+96*i,0x106b480+96*i}) Call(f);
        }
        Call(0xb661b0);
        for (U i=0;i<6;++i) {
            auto t=types[i]=Lookup(descriptors[i]);
            Check(t && Word(t+8)==sizes[i] && t==Call(0x60b690+32*i));
            Check(Word(t+28)==loads[i] && Word(t+20)==saves[i]);
            std::printf("%s %u\n",reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),Word(t+12));
        }
        reftest::Text name;
        name.assign("entity",6);
        Call(0x55f190,{0,P(&name)},{P(entity),P(&spec)});
        name.assign("mesh",4);
        Call(0x5acd60,{0,P(&name)},{P(mesh),P(&spec)});
        entityRef[0]=P(entity);
        entityRef[1]=Lookup(0x153659c);
        Check(Call(0x6050e0)==entityRef[1]);
        U ref[2]{};
        Check(Call(0x6050d0,{P(entity),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==entityRef[0] && ref[1]==entityRef[1]);
        Check(Call(0x605090,{},{P(ref)})==P(entity));
        meshRef[0]=P(mesh);
        meshRef[1]=Lookup(0x15371cc);
    }
    EntitySetup(const EntitySetup&)=delete;
    ~EntitySetup() {
        Call(Slot(P(mesh),2),{0,P(mesh)},{0});
        Call(Slot(P(entity),2),{0,P(entity)},{0});
        for (U i=6;i--;) {
            auto t=types[i];
            for (U fn:{Slot(t,2),Slot(t,2)+96}) {
                U tmp[25]{};
                Call(0xb5cb00,{0,P(tmp)});
                tmp[0]=Word(t);
                Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
                Check(tmp[0]==0x131f4a4);
            }
            Call(0x10a3410+144*i);
            Call(0x10a33b0+144*i);
            Check(Word(t)==0x131f4a4);
        }
        U factory=P(ani32::active);
        Call(0x5da670,{factory});
        Call(0xbbc8a0,{},{factory});
    }
    static Ref Animation() {
        Ref r{};
        auto name=anires::Name(".sca");
        Call(0x5dabf0,{},{P(&r),P(name.c_str())});
        Check(r.ptr && r.control);
        return r;
    }
    void Bind(bvser32::Writer& a) {
        for (auto* p:{entityRef,meshRef}) Call(0xb67050,{P(p),0,0,0,0,P(&a)});
    }
    void Bind(bvser32::Reader& a) {
        for (auto* p:{entityRef,meshRef}) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(p)});
    }
};
} // namespace sti32
