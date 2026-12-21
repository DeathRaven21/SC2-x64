#include "../src/moho/UnitWeapon.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"
#include "blueprint_types.h"
#include "weaponpriority_fixture.h"

namespace wpriority {
using namespace Moho;
using namespace gpg;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory values[7];
    RProjectileBlueprint* result=nullptr;
    const EntityCategory& LookupCategory(const char* name) const override {
        std::printf("{%s}",name);
        for (U i=0;i<7;++i) if (!std::strcmp(categories[i],name)) return values[i];
        std::abort();
    }
    RProjectileBlueprint* FindProjectile(const RResId& name) override {
        std::printf("(%s)",name.mName.c_str());
        return result;
    }
    Rules() {
        for (U i=0;i<7;++i) {
            auto& c=values[i];
            if (i%2) c.mHelper.mRules=this;
            for (U j=0;j<i;++j) c.mSet.Add(32*i+j*j*11);
        }
    }
};
struct Silo final : IAiSiloBuild {
    bool Full(int) override { std::abort(); }
    int Ammo(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
    void RefreshWeapons() override { Emit(0x528); }
};
struct Native {
    Sim sim;
    Unit unit;
    Rules rules;
    Silo silo;
    RWeaponBlueprint bp{"weapon",&rules};
    RProjectileBlueprint shell{"shell",&rules};
    UnitWeapon weapon;
    using Vector=std::vector<EntityCategory>;
    Vector& v=weapon.mTargetPriorities;
    RType* list;
    const RIndexed* idx;
    Native() {
        WEAPONPRIORITY_RegisterReflection();
        WEAPONPRIORITY_RegisterReflection();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        list=bptest::Describe<Vector>();
        idx=list->IsIndexed();
        Check(idx && list->mSerLoad && list->mSerSave);
        sim.mRules=&rules;
        weapon.mUnit=&unit;
        weapon.mSim=&sim;
        weapon.mBlueprint=&bp;
    }
    void Projectile(const char* name,bool attached,bool hit) {
        unit.mSiloBuild=attached?&silo:nullptr;
        rules.result=hit?&shell:nullptr;
        weapon.mProjectile=hit?nullptr:&shell;
        weapon.SetProjectile(name);
        Emit(weapon.mProjectile==&shell);
    }
    void Reset(U n,U start) {
        bp.mTargetPriorities.clear();
        for (U j=0;j<n;++j) bp.mTargetPriorities.emplace_back(categories[(start+j)%7]);
        weapon.ResetTargetPriorities();
    }
    U Size() const { return U(v.size()); }
    void Clear() { v.clear(); }
    void Reserve(U n) { v.reserve(n); }
    void Insert(U at,U n,U src) { v.insert(v.begin()+at,n,v[src]); }
    void Resize(U n) { idx->SetCount(&v,n); }
    void Copy(U k) {
        auto copy=v;
        Resize(k);
        v=copy;
    }
    void Trace() {
        Check(idx->GetCount(&v)==int(Size()));
        bptest::Lexical(list,&v);
        for (U i=0;i<Size();++i) {
            auto r=idx->SubscriptIndex(&v,i);
            Check(r.mType==RTYPE_Of<EntityCategory>() && r.mObj==&v[i]);
            Emit(v[i].mHelper.mRules==&rules);
            Emit(v[i].mSet.mFirstWord);
            for (auto word:v[i].mSet.mWords) Emit(word);
            std::putchar('/');
        }
    }
    RRef Root() { return {&rules,RTYPE_Of<RRuleGameRules>()}; }
    void Encode(FILE* file,U) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(Root());
        a.Write(list,&v,nullptr);
    }
    void Decode(FILE* file,U) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(Root());
        a.Read(list,&v,nullptr);
    }
};
} // namespace wpriority
int main(int argc,char** argv) {
    return actorser::Cases<wpriority::Cases<wpriority::Native>>(argc,argv,"weaponpriority64.tmp");
}
