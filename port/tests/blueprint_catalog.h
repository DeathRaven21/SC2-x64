#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#ifdef _WIN64
#include "blueprint_types.h"
#include "../src/moho/GameRules.h"
#else
#include "orig32/blueprint_types.h"
#include "orig32/game_rules.h"
#endif

namespace catalogtest {
using bptest::Check;
inline std::string Key(int i) {
    if (i%13==0) return {};
    auto s=std::string(i%3 ? "FX/" : "Long\\Path\\To\\Effect\\")+std::to_string(i);
    if (i%7==0) { s+='\0'; s+="embedded"; }
    return s;
}
inline void Text(const std::string& s) {
    std::printf(" %u:",unsigned(s.size()));
    for (unsigned char c:s) std::printf("%02x",c);
}
template<class Rules> void Trace(Rules& r,int i,bool resolve) {
    Check(r.finds==i+1 && r.resolves==(resolve ? i+1 : 0));
    std::printf("%d %d",r.finds,bool(r.reply));
    Text(r.resolved); Text(r.lookup);
    std::puts("");
}

#ifdef _WIN64
using namespace Moho;
struct Rules final : RRuleGameRules {
    void* reply=nullptr;
    int serial=0,finds=0,resolves=0;
    std::string lookup,resolved,replacement;
    int NextBlueprintOrdinal() override { return ++serial; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    bool ResolveName(std::string& name) override {
        ++resolves;
        resolved=name;
        if (!replacement.empty()) name=replacement;
        return !replacement.empty();
    }
    template<class T> T* Find(const std::string& name) {
        lookup=name;
        ++finds;
        return static_cast<T*>(reply);
    }
    REmitterBlueprint* FindEmitter(const std::string& name) override { return Find<REmitterBlueprint>(name); }
    RTrailBlueprint* FindTrail(const std::string& name) override { return Find<RTrailBlueprint>(name); }
    RBeamBlueprint* FindBeam(const RResId& id) override { return Find<RBeamBlueprint>(id.mName); }
    RPropBlueprint* FindProp(const RResId& id) override { return Find<RPropBlueprint>(id.mName); }
    RProjectileBlueprint* FindProjectile(const RResId& id) override { return Find<RProjectileBlueprint>(id.mName); }
    RAiSkirmishItemBlueprint* FindSkirmishItem(const RResId& id) override { return Find<RAiSkirmishItemBlueprint>(id.mName); }
    RAiSkirmishEngineerBlueprint* FindSkirmishEngineer(const RResId& id) override { return Find<RAiSkirmishEngineerBlueprint>(id.mName); }
    RAiSkirmishFactoryBlueprint* FindSkirmishFactory(const RResId& id) override { return Find<RAiSkirmishFactoryBlueprint>(id.mName); }
    RAiSkirmishFormBlueprint* FindSkirmishForm(const RResId& id) override { return Find<RAiSkirmishFormBlueprint>(id.mName); }
    RAiSkirmishResponseBlueprint* FindSkirmishResponse(const RResId& id) override { return Find<RAiSkirmishResponseBlueprint>(id.mName); }
    RAiSkirmishBaseBlueprint* FindSkirmishBase(const RResId& id) override { return Find<RAiSkirmishBaseBlueprint>(id.mName); }
    RAiSkirmishArchetypeBlueprint* FindSkirmishArchetype(const RResId& id) override { return Find<RAiSkirmishArchetypeBlueprint>(id.mName); }
    RPlatoonBlueprint* FindPlatoon(const RResId& id) override { return Find<RPlatoonBlueprint>(id.mName); }
    RUnitBlueprint* FindUnit(const RResId& id) override { return Find<RUnitBlueprint>(id.mName); }
    RWeaponBlueprint* FindWeapon(const RResId& id) override { return Find<RWeaponBlueprint>(id.mName); }
    RVendorBlueprint* FindVendor(const RResId& id) override { return Find<RVendorBlueprint>(id.mName); }
    RVendorCostumeItemBlueprint* FindVendorCostumeItem(const RResId& id) override {
        return Find<RVendorCostumeItemBlueprint>(id.mName);
    }
    RMeshBlueprint* FindMesh(const RResId& id) override { return Find<RMeshBlueprint>(id.mName); }
    REntityCostumeBlueprint* FindCostume(const RResId& id) override { return Find<REntityCostumeBlueprint>(id.mName); }
    REntityCostumeSetBlueprint* FindCostumeSet(const RResId& id) override {
        return Find<REntityCostumeSetBlueprint>(id.mName);
    }
};

template<class T,class Returned=T> struct Driver {
    gpg::RType* type=gpg::RTYPE_Of<T>();
    Rules rules;
    gpg::RRef root{&rules,gpg::RTYPE_Of<RRuleGameRules>()};
    std::vector<T*> items;
    std::vector<std::unique_ptr<Returned>> replies;
    Driver() {
        gpg::RTYPE_Register(&typeid(Rules),root.mType,".?AVRRuleGameRules@Moho@@");
        Check(type && type->mSerSaveConstructArgs && type->mSerLoadConstruct && type->mFuncs[2]);
    }
    void Save(FILE* f,int count) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        out.PreRegisterOwned(root);
        for (int i=0;i<count;++i) {
            T* item;
            if constexpr (std::is_base_of_v<RBlueprint,T>) {
                item=new T("initial",&rules);
                item->mBlueprintId=Key(i);
            } else {
                item=new T;
                item->mSpec=&rules;
                item->mBlueprintId.mName=Key(i);
            }
            items.push_back(item);
            for (int j=0;j<2;++j) out.WritePointer(gpg::REF_Make(item),gpg::kTrackUnowned,nullptr);
        }
    }
    void Load(FILE* f,int count,bool resolve) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        in.PreRegister(root);
        for (int i=0;i<count;++i) {
            if constexpr (std::is_same_v<T,Returned>) rules.reply=i%5 ? items[i] : nullptr;
            else {
                replies.emplace_back(std::make_unique<Returned>("resolved",&rules));
                rules.reply=i%5 ? replies.back().get() : nullptr;
            }
            rules.replacement=i%4==0 ? "ALT\\Second\\Name" : "";
            auto* p=in.ReadPointer(nullptr);
            Check(p==in.ReadPointer(nullptr) && p->mObj==rules.reply && p->mType==gpg::RTYPE_Of<Returned>() &&
                  p->mState==gpg::kTrackOwned && !p->mShared);
            Trace(rules,i,resolve);
        }
    }
    ~Driver() {
        for (auto* item:items) gpg::REF_Make(item).Delete();
    }
};
#else
using namespace bptest;
struct Driver {
    U type;
    rules32::Rules rules;
    U (*create)(U,rules32::Rules&);
    std::vector<U> items,replies;
    U returned;
    Driver(U t,unsigned slot,U(*fn)(U,rules32::Rules&),U replyType=0)
        : type(t),rules(slot),create(fn),returned(replyType ? replyType : t) {
        Check(Word(type+0x10) && Word(type+0x18) && Word(type+0x50));
    }
    void Save(FILE* f,int count) {
        bvser32::Writer out(f);
        rules.Bind(out);
        for (int i=0;i<count;++i) {
            U item=create(type,rules);
            auto key=Key(i);
            Call(0x405770,{0,item+8},{P(key.data()),U(key.size())});
            items.push_back(item);
            U ref[]{item,type};
            for (int j=0;j<2;++j) Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(ref),1,0});
        }
    }
    void Load(FILE* f,int count,bool resolve) {
        bvser32::Reader in(f);
        rules.Bind(in);
        for (int i=0;i<count;++i) {
            if (type==returned) rules.reply=i%5 ? items[i] : 0;
            else {
                replies.push_back(create(returned,rules));
                rules.reply=i%5 ? replies.back() : 0;
            }
            rules.replacement=i%4==0 ? "ALT\\Second\\Name" : "";
            auto p=Call(0xb66610,{},{P(&in),0});
            Check(p==Call(0xb66610,{},{P(&in),0}) && Word(p)==rules.reply &&
                  Word(p+4)==returned && Word(p+16)==2);
            Trace(rules,i,resolve);
        }
    }
    ~Driver() {
        auto fn=Word(type+0x50);
        for (U p:items) Call(fn,{},{p});
        Call(fn,{},{0});
        for (U p:replies) Call(Word(returned+0x50),{},{p});
    }
};
#endif

template<class D> void Run(D& driver,int count,bool resolve,const char* path) {
    auto* f=std::fopen(path,"w+b");
    Check(f);
    driver.Save(f,count);
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::rewind(f);
    driver.Load(f,count,resolve);
    Check(std::fgetc(f)==EOF);
    std::fclose(f);
    std::remove(path);
}
} // namespace catalogtest
