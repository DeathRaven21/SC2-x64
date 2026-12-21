#include "ability_runtime.h"
#include "ability_fx_fixture.h"
#include "../src/moho/AbilityEffects.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/UnitWeapon.h"

namespace abilityfx {
using namespace Moho;
struct Effect : IEffect {
    U id=0;
    gpg::RType* GetClass() const override { std::abort(); }
    gpg::RRef GetDerivedObjectRef() override { std::abort(); }
    void SetParameter(unsigned index,float value) override { Show(index);Show(Bits(value)); }
};
struct Native : IEffectManager,IAiAttacker {
    Unit owner;
    UnitWeapon weapon;
    modifiers::Army army;
    std::vector<std::unique_ptr<Effect>> active;
    AbilityEffects saved;
    Native() { army.sim.mEffects=this; }
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponByLabel(const std::string& name) const override {
        std::printf("{%s}",name.c_str());
        return name=="miss"?nullptr:const_cast<UnitWeapon*>(&weapon);
    }
    void Lookup(const char* name,bool has) {
        owner.mAttacker=has?this:nullptr;
        Show(owner.WeaponByLabel(name)==&weapon);
    }
    IEffect* New(bool attach,Entity& e,int bone,const char* path,int index,bool flag) {
        Check(&e==static_cast<Entity*>(&owner));
        Trace(attach,bone,path,index,flag);
        auto& effect=active.emplace_back(std::make_unique<Effect>());
        effect->id=U(active.size());
        return effect.get();
    }
    IEffect* CreateAttached(Entity& e,int bone,const char* path,int index,bool flag) override {
        return New(true,e,bone,path,index,flag);
    }
    IEffect* CreateDetached(Entity& e,int bone,const char* path,int index,bool flag) override {
        return New(false,e,bone,path,index,flag);
    }
    void Destroy(IEffect& effect) override {
        auto id=static_cast<Effect&>(effect).id;
        Show(0xd0+id);active.at(id-1).reset();
    }
    void Run(const Sample& s) {
        owner.mArmy=s.owner?&army:nullptr;army.mConstant.mIndex=s.army;
        std::vector<RAbilityBlueprintEffectDefinition> defs(s.definitions);
        for (U j=0;j<s.definitions;++j) {
            auto& d=defs[j];
            d.mScale=s.scale;d.mAttached=s.attach^(j&1);d.mUseOwnerArmy=s.useOwner^(j>1);
            d.mBones.assign(bones,bones+(s.boneCount+j)%4);
            d.mEmitters.assign(emitters,emitters+(s.emitterCount+j)%4);
        }
        EmitAbilityEffects(army.sim,owner,defs,s.save?&saved:nullptr);
        Show(U(saved.size()));
        for (U i=0;i<saved.size();++i) {
            Check(saved[i].Get()==active[i].get() && saved[i].Get()->mWeakHead==&saved[i]);
            if (i%3==0) active[i].reset();
        }
        for (auto& ref:saved) Show(ref.Get()?static_cast<Effect*>(ref.Get())->id:0);
        RemoveAbilityEffects(army.sim,saved);
        Check(saved.empty());
        active.clear();
    }
};
} // namespace abilityfx
int main(int argc,char** argv) {
    return abilityfx::Cases<abilityfx::Native>(argc,argv);
}
