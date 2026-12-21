#pragma once
#include "commandtask.h"
#include "abilitybp.h"
#include "entity_category.h"
#include "../stiunitinfo_fixture.h"

namespace unit32 {
using namespace unitinfo;
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using category32::Category;
struct Weapon {
    Category first,second;
    int layer;
    Category layers[5];
    float f0,f1,f2;
    bool flag;
    void Init() { Check(Call(0x61bcc0,{},{P(this)})==P(this)); }
    void Drop() { Call(0x61bfa0,{},{P(this)}); }
};
struct Ability {
    U vt,bp;
    int activation,cooldown,state;
    bool enabled,activated;
    stats32::Text name;
    U task;
    void Init() {
        U ref[2]{};
        Call(0x617410,{},{P(ref),P(this)});
        Check(ref[0]==P(this) && vt==0x1361d10);
    }
    void Drop() { Call(0x6174e0,{},{P(this)}); }
};
struct Upgrade {
    bool flag;
    reftest::Text name;
};
static_assert(sizeof(Weapon)==0x130 && sizeof(Ability)==0x38 && sizeof(Upgrade)==0x20);

struct Setup {
    static U Register() {
        U command=command32::Register();
        // Initialize both counters before the blueprint-specific type-name hook.
        taskcounts32::Count(0x409980);
        taskcounts32::Count(0x653f00);
        ability32::RegisterAbility();
        category32::RegisterCategory();
        for (U f:{0x1067d50,0x1067d70,0x1067db0,0x1067dd0,0x1067e10,0x1067e30}) Call(f);
        for (U f:{0x615010,0x615060,0x615090,0x615c50,0x6150c0,
                  0x6152b0,0x6152e0,0x615cf0,0x615310,
                  0x615460,0x6154d0,0x615500,0x615d50,0x615530}) Call(f);
        for (U i=0;i<3;++i) {
            Call(0x106b9a0+96*i);
            Call(0x106b9c0+96*i);
        }
        Call(0xb661b0);
        return command;
    }
    U command=Register();
    rules32::Rules rules{0x9c};
    ability32::Ability bp{};
    command32::Task task{};
    U types[3]{},bpRef[2]{P(&bp),Lookup(0x15342b4)},taskRef[2]{P(&task),command};
    Setup() {
        bp.Init(rules,"test");
        task.Init();
        for (U j=0;j<3;++j) {
            constexpr U desc[]{0x153e5fc,0x153df4c,0x153e620};
            constexpr U sizes[]{0x130,0x38,0x20};
            constexpr U load[]{0x615020,0x615290,0x615470};
            constexpr U save[]{0x615040,0x6152a0,0x6154a0};
            auto t=types[j]=Lookup(desc[j]);
            Check(t==Call(0x6171d0+32*j) && Word(t+8)==sizes[j]);
            Check(Word(t+20)==save[j] && Word(t+28)==load[j]);
            for (int k=0;k<6;++k) Check(bool(Word(t+0x48+k*4))==(j==1));
            std::printf("%s %d\n",ability32::Name(t),Word(t+12));
        }
        U base=Word(types[1]+0x2c);
        Check(base && Word(base+4)==Lookup(0x1533ad0) && !Word(base+8));
    }
    ~Setup() {
        task.Drop();
        Call(0x547410,{0,P(&bp)},{0});
        for (U i=3;i--;) {
            U t=types[i];
            for (U fn:{Slot(t,2),Slot(t,2)+96}) {
                U tmp[25]{};
                Call(0xb5cb00,{0,P(tmp)});
                tmp[0]=Word(t);
                if (i==1) {
                    if (fn==Slot(t,2)) Call(0x615250,{P(tmp)});
                    else {
                        Call(0x615cb0,{P(tmp)});
                        Call(0x615cd0,{P(tmp)});
                    }
                    for (int k=18;k<24;++k) Check(tmp[k]==Word(t+4*k));
                }
                Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
                Check(tmp[0]==0x131f4a4);
            }
            Call(0x10a3c80+144*i);
            Call(0x10a3c20+144*i);
        }
        command32::Finish();
    }
    void Bind(bvser32::Writer& a) {
        rules.Bind(a);
        for (auto p:{bpRef,taskRef}) Call(0xb67050,{P(p),0,0,0,0,P(&a)});
    }
    void Bind(bvser32::Reader& a) {
        rules.Bind(a);
        for (auto p:{bpRef,taskRef}) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(p)});
    }
    static Category& At(Weapon& v,U j) {
        return !j ? v.first:j==1 ? v.second:v.layers[j-2];
    }
    void FillCategory(Category& c,U i,U j) {
        c.Reset();
        c.Init();
        c.helper=Rules(i,j) ? P(&rules):0;
        for (U k:Ordinals(i,j)) Check(c.Add(k));
    }
    void VerifyCategory(Category& c,U i,U j) {
        Check(!c.helper || c.helper==P(&rules));
        CheckCategory(i,j,bool(c.helper),c.first,c.begin,c.end);
    }
    void Fill(Weapon& v,U i) {
        Sample s(i);
        for (U j=0;j<7;++j) FillCategory(At(v,j),i,j);
        v.layer=s.layer;
        v.f0=s.f0;
        v.f1=s.f1;
        v.f2=s.f2;
        v.flag=s.flag;
    }
    void Fill(Ability& v,U i) {
        Sample s(i);
        v.bp=s.bp? P(&bp):0;
        v.activation=s.activation;
        v.cooldown=s.cooldown;
        v.state=s.state;
        v.enabled=s.enabled;
        v.activated=s.activated;
        Call(0x405770,{0,P(&v.name)},{P(s.name.data()),U(s.name.size())});
        v.task=s.task? P(&task):0;
    }
    void Fill(Upgrade& v,U i) {
        Sample s(i);
        v.flag=s.upgrade;
        v.name.assign(s.label.data(),s.label.size());
    }
    void Verify(Weapon& v,U i) {
        for (U j=0;j<7;++j) VerifyCategory(At(v,j),i,j);
        CheckWeapon(i,v.layer,v.f0,v.f1,v.f2,v.flag);
    }
    void Verify(Ability& v,U i) {
        Check(!v.bp || v.bp==P(&bp));
        Check(!v.task || v.task==P(&task));
        CheckAbility(i,bool(v.bp),v.activation,v.cooldown,v.state,v.enabled,v.activated,
                     {v.name.c_str(),v.name.size},bool(v.task));
    }
    void Verify(Upgrade& v,U i) { CheckUpgrade(i,v.flag,{reftest::Data(v.name),v.name.size}); }
};
} // namespace unit32
