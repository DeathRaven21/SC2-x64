#pragma once
#include "sti_unit_arrays.h"
#include "sti_unit_constant.h"
#include "sti_unit_ids.h"
#include "economy.h"
#include "posearchive.h"
#include "../stiunitvariable_fixture.h"

namespace unit32 {
using namespace unitvar;
struct PoseRef { U object,control; };
struct alignas(8) Variable {
    Fields data;
    stats32::Text strings[2];
    Amounts economy;
    Entities entities;
    PoseRef poses[2];
    unitids::Ids lists[3];
    Arrays arrays;
    Attributes attributes;
    void Init() {
        Check(Call(0x68ce80,{},{P(this)})==P(this));
        Default(data);
        for (const auto& p:poses) Check(!p.object && !p.control);
        for (auto& list:lists) Check(!list.Size() && list.Capacity()==8);
        for (auto id:entities) Check(id==0xf0000000u);
        for (const auto& row:economy) for (float f:row) Check(f==0);
        for (auto& s:strings) Check(!s.size && s.capacity==15);
        unitconstant::CheckDefaults(attributes.values);
    }
    void Destroy() { Call(0x620d30,{},{P(this)}); }
    void Copy(Variable& v) { Check(Call(0x61f290,{0,P(&v)},{P(this)})==P(this)); }
    void Assign(Variable& v) { Check(Call(0x67bb20,{P(&v)},{P(this)})==P(this)); }
    void Local(U i) {
        for (U j=0;j<3;++j) {
            auto& out=lists[j];
            out.Reset(j);
            for (U k=0;k<ListCount(i,j);++k) out.Push(ListValue(i,j,k));
        }
    }
};
static_assert(sizeof(Variable)==0x450 && offsetof(Variable,poses)==0xe0 && offsetof(Variable,arrays)==0x180);
static_assert(offsetof(Variable,attributes)==0x398);

struct VariableSetup : ArraySetup {
    AttributesSetup attrs{*this};
    U type{},shared{},pose{},index{};
    pose32::Pose samples[2];
    U controls[3]{};
    VariableSetup() {
        econ32::Register();
        for (U f:{0x106b3a0,0x106b3c0,0x106b880,0x106b8a0,0x51c3f0,0x51c5f0,
                  0x1067040,0x1067060,0x10670a0,0x10670c0,0x1067310,0x1067330,
                  0x106a430,0x106a450,0x106a480,0x106a4c0,0x106a4e0,0x106a510,0x106a550,
                  0x106ad30,0x106ad50,0x106ad70,0x106ada0,0x1070200,0x106aea0,
                  0x108efa0,0x108efc0,0x108f000,0x108f020,0x108f040,0x108f080,0x108f0c0,0x108f0e0}) Call(f);
        animarchive::RegisterPoseTypes();
        for (U f:{0x615a50,0x615a90,0x615ac0,0x6167e0,0x615af0,0x615b20,
                  0x106bb80,0x106bba0,0x106bc40,0xb661b0}) Call(f);
        type=Lookup(0x153e68c);
        Check(type==Call(0x617270) && Word(type+8)==sizeof(Variable));
        attrs.CheckType(type,0x615a60,0x615a80);
        Check(Call(0x61a980)==Lookup(0x153e7ac));
        pose=Lookup(0x153c60c);
        shared=Lookup(0x153e778);
        Check(shared==0x1938d78 && Word(shared+8)==8);
        index=Call(Slot(shared,6),{0,shared});
        Check(index==shared+100 && index==Call(Slot(shared,7),{0,shared}));
        Check(!Call(Slot(shared,6)) && !Call(Slot(shared,7)));
        std::printf("%s %d\n",ability32::Name(shared),Word(shared+12));
        bptest::ReleaseType(shared);
        U tmp[26]{};
        Call(0xb5cb00,{0,P(tmp)});
        tmp[0]=Word(shared);
        Call(0x619380,{0,0,0,0,P(tmp)});
        Check(tmp[0]==0x131f4a4);
        for (U j=1;j<=2;++j) {
            U p=samples[j-1].p;
            Word(p+0x28)=floats::Bits(Scale(j));
            Word(p+0x2c)=floats::Bits(Time(j));
        }
    }
    ~VariableSetup() {
        Call(0x10a3f80);
        Call(0x10a4040);
        Call(0x10a3f50);
        Call(0x10a3ef0);
        animarchive::UnregisterPoseTypes();
    }
    void FillVariable(Variable& v,U i) {
        Input s(i);
        v.data=s.data;
        v.entities=s.entities;
        v.economy=s.economy;
        for (U j=0;j<2;++j) {
            auto& t=s.strings[j];
            Call(0x405770,{0,P(&v.strings[j])},{P(t.data()),U(t.size())});
            U k=PoseId(i,j);
            v.poses[j]={k ? samples[k-1].p:0,0};
        }
        v.Local(i);
        Set(v.arrays,i);
        attrs.Fill(v.attributes,i);
    }
    void VerifyPose(PoseRef& v,U id,bool loaded) {
        U p=P(&v);
        Check(Call(Slot(index,1),{0,index},{p})==bool(id));
        Check(Call(0x616840,{p})==v.object);
        Check(Call(0x616850,{p})==(id ? 0:U(-1)));
        Check(Call(0x616860,{0,p})==!id);
        U ref[2]{};
        Call(Slot(index,0),{0,index},{P(ref),p,U(-3)});
        Check(ref[0]==v.object && ref[1]==pose);
        U slot[]{p,shared};
        stats32::Text text{};
        Call(Slot(shared,4),{0,shared},{P(&text),P(slot)});
        auto display=stats32::Take(text);
        if (!id) {
            Check(!v.object && !v.control && display=="NULL");
            return;
        }
        Check(display.size()>2 && display.front()=='[' && display.back()==']');
        Check(Word(v.object+0x28)==floats::Bits(Scale(id)));
        Check(Word(v.object+0x2c)==floats::Bits(Time(id)));
        if (!loaded) Check(v.object==samples[id-1].p && !v.control);
        else {
            Check(v.object!=samples[id-1].p && v.control);
            if (!controls[id]) controls[id]=v.control;
            Check(controls[id]==v.control);
        }
    }
    void VerifyVariable(Variable& v,U i,bool loaded) {
        std::array<std::string,2> names;
        for (U j=0;j<2;++j) {
            names[j].assign(v.strings[j].c_str(),v.strings[j].size);
            VerifyPose(v.poses[j],PoseId(i,j),loaded);
        }
        unitvar::Verify(i,v.data,v.economy,v.entities,names,loaded);
        U local=loaded ? 13:i;
        for (U j=0;j<3;++j) {
            Check(v.lists[j].Size()==ListCount(local,j));
            for (U k=0;k<v.lists[j].Size();++k) Check(v.lists[j].begin[k]==ListValue(local,j,k));
        }
        VerifyArrays(v.arrays,i);
        for (U j=0;j<unitarrays::Count(i);++j)
            Check(Call(0x616870,{j,P(v.arrays.weapons)})==P(&v.arrays.W(j)));
        attrs.Verify(v.attributes,i);
    }
};
} // namespace unit32
