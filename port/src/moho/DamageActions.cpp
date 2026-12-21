#include "DamageActions.h"
#include "AniLuaInternal.h"
#include "Damage.h"
#include "EntityClass.h"
#include "LuaVectors.h"
#include "NavigationAgent.h"
#include "SimLuaContext.h"
#include "Unit.h"
#include "UnitMotion.h"

namespace Moho {
namespace {
using State=lua_State*;
using ani_lua::Invoke;

const char* Type(State L,int index) {
    auto* type=LuaArgument(L,index).ToString();
    if (!type) throw LuaRuntimeError("Expected a damage type");
    return type;
}

int TakeDamage(State L) {                                                     // 0x7c3200
    auto* unit=Unit::Require(L,1);
    auto* from=LuaArgument(L,2).IsNil() ? nullptr:Entity::Require(L,2);
    float amount=LuaArgument(L,3).ToNumber();
    unit->TakeDamage(from,amount,LuaArgument(L,4).ToString());
    return 0;
}

template<CDamage::EMethod method,bool force=false>
int Apply(State L) {
    auto& sim=RequireLuaSimulation(L);                                        // 0xecd710
    CDamage d(sim);
    if (!LuaArgument(L,1).IsNil())
        d.mInstigator.Set(RequireScriptObject<Entity>(L,1,true));             // 0x6f38f0
    d.mOrigin=SCR_ReadVector3(LuaObject(L,2));
    d.mMethod=method;
    if constexpr (method==CDamage::SINGLE_TARGET) {                            // 0x866310
        d.mTarget.Set(Entity::Require(L,3));
        d.mAmount=LuaArgument(L,4).ToNumber();
        d.mType=Type(L,5);
        auto* target=d.mTarget.Get();
        if (target) d.mVector=target->mVariable.mTransform28.position-d.mOrigin;
        lua_pushnumber(L,d.Apply(sim) ? 1.f:0.f);
    } else {
        d.mMinMaxRadius.mMin=LuaArgument(L,3).ToNumber();
        if constexpr (method==CDamage::RING_EFFECT)
            d.mMinMaxRadius.mMax=LuaArgument(L,4).ToNumber();
        constexpr int amount=method==CDamage::RING_EFFECT ? 5:4;
        d.mAmount=LuaArgument(L,amount).ToNumber();
        d.mType=Type(L,amount+1);
        if constexpr (force) {                                                // 0x866e00
            if (lua_gettop(L)==6) d.mDamageFriendly=LuaArgument(L,6).ToBoolean();
            int count=(d.mMinMaxRadius.mMin<=0 || d.mAmount<=0) ? 0:d.Force(sim);
            lua_pushnumber(L,float(count));
        } else {                                                              // 0x8666e0, 0x866a50
            d.mDamageFriendly=LuaArgument(L,amount+2).ToBoolean();
            if (lua_gettop(L)==amount+3)
                d.mDamageSelf=LuaArgument(L,amount+3).ToBoolean();
            lua_pushnumber(L,float(d.Apply(sim)));
        }
    }
    return 1;
}

template<bool scaled>
int Knockback(State L) {
    auto origin=SCR_ReadVector3(LuaObject(L,1));
    auto* unit=Unit::Require(L,2);
    if (unit->IsDead() || !unit->mUnitMotion) return 0;
    auto direction=unit->GetPosition()-origin;
    direction.y=0;
    draw::Normalize(direction);
    auto* agent=unit->mNavigationAgent;
    LuaArgument force(L,3);
    if constexpr (scaled) {                                                   // 0x867460
        if (agent) {
            LuaArgument limit(L,4);
            float maxRadius=!limit.IsPresent() || limit.IsNil() ? 10.f:limit.ToNumber();
            if (maxRadius>agent->mRadius) {
                float magnitude=force.ToNumber()*(1.f-agent->mRadius/maxRadius);
                agent->mCorrection.x+=direction.x*magnitude;
                agent->mCorrection.z+=direction.z*magnitude;
            }
        }
    } else {                                                                  // 0x867170
        direction=direction*(force.IsNumber() ? force.ToNumber():1.f);
        if (agent) {
            agent->mCorrection.x+=direction.x;
            agent->mCorrection.z+=direction.z;
            agent->SetFacing({-direction.x,-direction.z});
        } else {
            unit->mUnitMotion->mVelocity.x=direction.x;
            unit->mUnitMotion->mVelocity.z=direction.z;
        }
    }
    // Both callbacks return one existing stack value, the final argument.
    return 1;
}

const LuaBinding unitMethod={"TakeDamage","TakeDamage(self, instigator, amount, damageType)",Invoke<TakeDamage>};
const LuaBinding actions[]={
    {"Damage","Damage(instigator, origin, target, amount, damageType)",Invoke<Apply<CDamage::SINGLE_TARGET>>},
    {"DamageArea","DamageArea(instigator,location,radius,amount,damageType,damageFriendly,[damageSelf])",
        Invoke<Apply<CDamage::AREA_EFFECT>>},
    {"DamageRing","DamageRing(instigator,location,minRadius,maxRadius,amount,damageType,damageFriendly,[damageSelf])",
        Invoke<Apply<CDamage::RING_EFFECT>>},
    {"MetaImpact","MetaImpact(instigator,location,fMaxRadius,iAmount,affectsCategory,[damageFriendly])",
        Invoke<Apply<CDamage::AREA_EFFECT,true>>},
    {"Knockback","Knockback(sourcePos, target, fForce, noFriction)",Invoke<Knockback<false>>},
    {"KnockbackScaledByRadius","KnockbackScaledByRadius(sourcePos, target, fForce, maxRadius)",
        Invoke<Knockback<true>>}
};
} // namespace

DamageActionBindings::DamageActionBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,unitMethod,"Unit",&UnitMethods()));
    for (auto& action:actions)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,action,"<global>",nullptr,sim));
}
} // namespace Moho