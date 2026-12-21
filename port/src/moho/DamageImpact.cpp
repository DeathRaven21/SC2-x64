#include "Damage.h"
#include "ArmyStats.h"
#include "EntityScript.h"
#include "LuaVectors.h"
#include "Projectile.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitLifecycle.h"
#include "../gpg/FloatMath.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
const float* Armor(const Unit& unit,const std::string& type) {                 // 0x7a2090
    if (!unit.mLifecycle) return nullptr;
    const auto& armor=unit.mLifecycle->mArmor;
    auto found=armor.find(type);
    return found==armor.end() ? nullptr:&found->second;
}
float Scale(const Unit& unit,float amount,const std::string& type) {          // 0x79ca40
    if (auto* factor=Armor(unit,type)) return *factor*amount;
    return amount;
}

template<class Push>
float DamageEvent(Entity& e,const char* name,int count,bool readResult,Push push) {
    ScopedWeakPtr<Entity> alive(&e);
    auto callback=e.Get(name);
    auto* L=callback.State();
    if (!L || !alive.Get()) return 0;
    int top=lua_gettop(L);
    float result=0;
    // Each original caller handles a Lua runtime error and restores the
    // stack. No access to the target after invoking an arbitrary callback.
    if (callback.Push() && lua_toboolean(L,-1) && e.Table().Push()) {
        push(L);
        int status=lua_pcall(L,count,readResult?1:0,0);
        if (!status && readResult) result=LuaArgument(L,-1).ToNumber();
    }
    lua_settop(L,top);
    return result;
}
void Source(lua_State* L,Entity* from) {
    if (!from || !from->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
}
void OnDamage(Entity& entity,const CDamage& damage,float amount,const LuaObject& direction) {
    DamageEvent(entity,"OnDamage",5,false,[&](lua_State* L) {                 // 0x868000, 0x868800
        Source(L,damage.mInstigator.Get());
        lua_pushnumber(L,gpg::LoadX87(amount));
        if (!direction.PushArgument(L).IsPresent()) lua_pushnil(L);
        lua_pushlstring(L,damage.mType.data(),damage.mType.size());
    });
}
void Record(const ScopedWeakPtr<Entity>& ref,const char* total,const char* perBlueprint,float amount) {
    auto* entity=ref.Get();
    if (!entity || !entity->mArmy) return;
    if (auto* stats=entity->mArmy->GetStats()) {
        stats->Add(total,amount);
        if (auto* unit=ref.Get() ? ref.Get()->AsUnit() : nullptr)
            stats->AddBlueprintStat(perBlueprint,unit->GetUnitBlueprint(),gpg::LoadX87(amount));
    }
}
} // namespace

float UnitArmorMultiplier(const Unit& unit,const std::string& type) {
    auto* factor=Armor(unit,type);
    return factor ? *factor:1.f;
}

float CDamage::Absorption(Entity& shield) const {                             // 0x867d90, 0x868650
    return DamageEvent(shield,"OnGetDamageAbsorption",4,true,[&](lua_State* L) {
        Source(L,mInstigator.Get());
        lua_pushnumber(L,gpg::LoadX87(mAmount));
        lua_pushlstring(L,mType.data(),mType.size());
    });
}

bool CDamage::Deal(Sim& sim) const {
    auto* target=mTarget.Get();
    if (!target || mAmount==0) return false;
    if (!mDamageSelf) {
        auto* source=mInstigator.Get();
        if (auto* shot=source ? source->AsProjectile() : nullptr) source=shot->mLauncher.Get();
        if (target==source) return false;
    }

    float amount=mAmount;
    if (auto* unit=target->AsUnit()) {
        amount=Scale(*unit,gpg::LoadX87(mAmount),mType);
        float ratio=amount/mAmount;
        if (auto* source=mInstigator.Get(); amount>0 && source && source->mArmy) {
            int army=int(unsigned(source->mArmy->mConstant.mIndex)+1u);
            DamageEvent(*unit,"OnDamageBy",2,false,[army](lua_State* L) {     // 0x686720, 0x6885f0
                lua_pushnumber(L,float(army));
            });
        }
        if (ratio>=2 && mTarget.Get())
            CallEntityMethod(*mTarget.Get(),"OnExtraDamageDealt",mType.c_str());
    }

    // Both counters are gated on the instigator, even the received total.
    // The signed amount is recorded before the positive damage check.
    Record(mInstigator,"DamageStats_TotalDamageDealt","Units_TotalDamageDealt",amount);
    if (mInstigator.Get())
        Record(mTarget,"DamageStats_TotalDamageReceived","Units_TotalDamageReceive",amount);
    target=mTarget.Get();
    if (!target || !(amount>0)) return false;
    SIM_Log(sim,"DealDamage(target=0x%08x, amt=%.1f)\n",target->mConstant.mEntity.value,amount);
    if (sim.mLua) {
        auto direction=SCR_VectorObject(sim.mLua,mVector);
        if (auto* live=mTarget.Get()) OnDamage(*live,*this,amount,direction);
    }
    return true;
}
} // namespace Moho
