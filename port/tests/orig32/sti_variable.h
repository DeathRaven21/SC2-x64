#pragma once
#include "sti_collections.h"
#include "sti_strings.h"
#include "scm_factory.h"
#include "../stivariable_fixture.h"
#include <memory>

namespace sti32 {
struct alignas(8) Variable {
    Ref model;
    U mesh;
    float vec[3];
    int i18;
    float f1c[3],pose[2][7],f60,f64;
    U id,padding;
    Collections arrays;
    int visibility,layer;
    Ref icon;
    U words[8];
    strings::Shared strings;
    int i110;
    bool flags[7];
    void Init() { Check(Call(0x6099c0,{},{P(this)})==P(this)); }
    void Drop() { Call(0x621170,{},{P(this)}); }
};
struct EntityPair { U id,padding; Variable value; };
static_assert(sizeof(Variable)==0x120 && sizeof(EntityPair)==0x128);
static_assert(offsetof(Variable,arrays)==0x70 && offsetof(Variable,visibility)==0xd8 && offsetof(Variable,flags)==0x114);

inline stivar::Fields Extract(const Variable& v) {
    stivar::Fields x;
    std::memcpy(x.vec,v.vec,sizeof x.vec);
    x.i18=v.i18;
    std::memcpy(x.f1c,v.f1c,sizeof x.f1c);
    std::memcpy(x.pose,v.pose,sizeof x.pose);
    x.f60=v.f60;
    x.f64=v.f64;
    x.id=v.id;
    x.visibility=v.visibility;
    x.layer=v.layer;
    std::memcpy(x.words,v.words,sizeof x.words);
    x.i110=v.i110;
    std::memcpy(x.flags,v.flags,sizeof x.flags);
    x.model=bool(v.model.ptr);
    x.mesh=bool(v.mesh);
    x.strings=bool(v.strings.ptr);
    return x;
}

struct VariableSetup : CollectionSetup {
    ani32::Factory *sca=ani32::active,*scm;
    std::unique_ptr<scm32::Registry> models;
    U type;
    U icon=42;
    VariableSetup() {
        ani32::active=nullptr;
        models=std::make_unique<scm32::Registry>();
        scm=ani32::active;
        scmtest::Generate(1);
        for (U f:{0x1067b70,0x1067b90,0x1067e10,0x1067e30}) Call(f);
        auto stringsType=strings::Register();
        for (U f:{0x609b80,0x609bb0,0x60a960,0x609be0,0x106b6a0,0x106b6c0}) Call(f);
        Call(0xb661b0);
        type=Call(0x60b760);
        Check(type==Lookup(0x153db14) && Word(type+8)==0x120 && Word(type+12)==2);
        Check(Word(type+28)==0x609b60 && Word(type+20)==0x609b70);
        Check(Word(stringsType+0x48)==0x60bc60 && Word(stringsType+0x50)==0x60bd00);
        std::printf("%s %u\n",bptest::Name(type),Word(type+12));
        for (U j=0;j<6;++j) {
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(j<4 ? vectors[j]:type);
            if (j>=4) {
                Call(0x609980,{P(tmp)});
                Check(tmp[3]==2);
            }
            U fn=j<4 ? 0x60dde0+64*j:j==4 ? 0x6098e0:0x609940;
            Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        Variable v{};
        v.Init();
        stivar::VerifyFields(Extract(v),{});
        Check(!v.icon.ptr);
        v.Drop();
    }
    ~VariableSetup() {
        Call(0x10a3770);
        Call(0x10a3710);
        strings::Finish();
        ani32::active=scm;
        models.reset();
        ani32::active=sca;
    }
    void Sca() { ani32::active=sca; anires::input=&scatest::file; }
    void Scm() { ani32::active=scm; anires::input=&scmtest::file; }
    static Ref Model() {
        auto name=anires::Name(".scm");
        Ref model{};
        Check(Call(0x5d9300,{},{P(&model),P(name.c_str()),0})==P(&model));
        Check(model.ptr && model.control);
        return model;
    }
    void Fill(Variable& v,const stivar::Fields& x,const Ref& model,strings::RawMap& strings) {
        if (x.model) Call(0x61fcc0,{P(&v.model),P(&model)});
        v.mesh=x.mesh ? P(mesh):0;
        std::memcpy(v.vec,x.vec,sizeof x.vec);
        v.i18=x.i18;
        std::memcpy(v.f1c,x.f1c,sizeof x.f1c);
        std::memcpy(v.pose,x.pose,sizeof x.pose);
        v.f60=x.f60;
        v.f64=x.f64;
        v.id=x.id;
        v.visibility=x.visibility;
        v.layer=x.layer;
        v.icon={&icon,nullptr};
        std::memcpy(v.words,x.words,sizeof x.words);
        if (x.strings) v.strings={P(&strings),0};
        v.i110=x.i110;
        std::memcpy(v.flags,x.flags,sizeof x.flags);
    }
    void ExpectVariable(Variable& v,U i) {
        stivar::VerifyFields(Extract(v),stivar::Sample(i));
        Check(v.icon.ptr==&icon && (!v.mesh || v.mesh==P(mesh)));
        if (v.strings.ptr) strings::Verify(*reinterpret_cast<strings::RawMap*>(v.strings.ptr),stistr::Expected(13));
        Verify(v.arrays,i);
    }
};
} // namespace sti32
