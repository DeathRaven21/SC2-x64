#pragma once
#include "sti_unit_info.h"
#include "statvalues.h"
#include "../stiunitconstant_fixture.h"

namespace unit32 {
struct Attributes {
    U unit;
    Category category;
    std::array<float,29> values;
    int number,command,toggle,fire;
    bool x,y,z;
    void Init() {
        Check(Call(0x68cd60,{P(this)})==P(this));
        Check(!unit && !category.helper && category.begin==category.end && category.begin==category.small);
        Check(!number && !command && !toggle && !fire && x && y && z);
        unitconstant::CheckDefaults(values);
    }
    void Copy(Attributes& src) {
        Check(Call(0x61f130,{0,0,0,0,P(this),P(&src)})==P(this));
        Check(category.begin!=src.category.begin);
    }
    void Destroy() { category.Reset(); }
};
static_assert(sizeof(Attributes)==0xb8 && offsetof(Attributes,number)==0xa4);

// Start after Setup. It has already installed primitives, categories, rules,
// ability types, the layer, command caps and the unit state enum.
struct AttributesSetup {
    Setup& info;
    rules32::Rules catalog{0x3c};
    U attr{},ref[2]{},object[0x900/4]{};
    explicit AttributesSetup(Setup& s):info(s) {
        for (U f:{0x1063ec0,0x1063f00,0x10675d0,0x1067b10,0x1067ff0,0x1068010,0x1068a10,
                  0x10630a0,0x1067cf0,0x1067d10,0x10686d0,0x10686f0,0x1068710,0x1068730,0x1068750,
                  0x1068780,0x10687c0,0x10687e0,0x1075ad0,0x106b8e0,0x106b900,
                  0x1069960,0x1069980,0x1069a20,0x1069a40}) Call(f);
        for (U fn=0x1069a80;fn<0x1069d80;fn+=32) Call(fn);
        Call(0x1069d80);
        Call(0x1069db0);
        for (U fn=0x1069df0;fn<0x1069ed0;fn+=32) Call(fn);
        for (U f:{0x1069950,0x1069ef0,0x106f570,0x615680,0x6156b0,0x6156e0,
                  0x615db0,0x615710,0x106bac0,0x106bae0,0xb661b0}) Call(f);
        auto t=Lookup(0x1539c60);
        Check(t==Call(0x61b1f0) && Word(t+8)==sizeof(object));
        reftest::Text name;
        name.assign("test-unit",9);
        Check(Call(0x590ad0,{0,P(&catalog)},{P(object),P(&name)})==P(object));
        catalog.reply=P(object);
        Check(Call(0x61b140,{P(object),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==P(object) && ref[1]==t && Call(0x61b100,{},{P(ref)})==P(object));
        attr=Lookup(0x153e640);
        Check(attr==Call(0x617230) && Word(attr+8)==sizeof(Attributes));
        CheckType(attr,0x615690,0x6156a0);
        U ops[25]{};
        for (U f:{0x616bb0,0x616bc0,0x616bd0}) Call(f,{P(ops)});
        for (U i=18;i<24;++i) Check(ops[i]==Word(s.types[1]+4*i));
    }
    static void CheckType(U t,U load,U save) {
        Check(Word(t+28)==load && Word(t+20)==save);
        for (U i=0;i<6;++i) Check(!Word(t+0x48+4*i));
        std::printf("%s %d\n",ability32::Name(t),Word(t+12));
        for (U fn:{Slot(t,2),Slot(t,2)+96}) {
            U temp[25]{};
            Call(0xb5cb00,{0,P(temp)});
            temp[0]=Word(t);
            Call(fn,{0,P(temp),0,0,P(temp)},{0});
            Check(temp[0]==0x131f4a4);
        }
    }
    ~AttributesSetup() {
        Call(Slot(P(object),2),{0,P(object)},{0});
        Call(0x10a3e30);
        Call(0x10a3dd0);
    }
    void Bind(bvser32::Writer& a) { catalog.Bind(a); }
    void Bind(bvser32::Reader& a) { catalog.Bind(a); }
    void Fill(Attributes& v,U i) {
        unitconstant::Input s(i);
        info.FillCategory(v.category,i,7);
        v.unit=s.blueprint ? P(object):0;
        v.values=s.values;
        v.number=s.number;
        v.command=s.command;
        v.toggle=s.toggle;
        v.fire=s.fire;
        v.x=s.flags[0]; v.y=s.flags[1]; v.z=s.flags[2];
    }
    void Verify(Attributes& v,U i) {
        Check(!v.unit || v.unit==P(object));
        info.VerifyCategory(v.category,i,7);
        unitconstant::Verify(i,bool(v.unit),v.values,v.number,v.command,v.toggle,v.fire,v.x,v.y,v.z);
    }
};
} // namespace unit32
