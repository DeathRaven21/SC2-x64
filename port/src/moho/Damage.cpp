#include "Damage.h"
#include "AniLuaInternal.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "Entity.h"
#include "InstanceCounter.h"
#include "SerializedEnum.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
InstanceCounter damageCount{"class Moho::CDamage"};                            // 0x72b770
gpg::Vector3 CopyVector(const gpg::Vector3& v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}
template<ScopedWeakPtr<Entity> CDamage::*member>
int Get(lua_State* L) {                                                       // 0x865cf0, 0x866000
    auto* entity=(RequireScriptObject<CDamage>(L,1)->*member).Get();
    if (!entity || entity->mVariable.mUnknown115 || !entity->Table().PushArgument(L).IsPresent())
        lua_pushnil(L);
    return 1;
}
template<ScopedWeakPtr<Entity> CDamage::*member>
int Set(lua_State* L) {                                                       // 0x865e50, 0x866160
    auto* damage=RequireScriptObject<CDamage>(L,1);
    (damage->*member).Set(Entity::Require(L,2));
    return 0;
}
using ani_lua::Invoke;
const LuaBinding methods[]={
    {"GetInstigator","CDamage:GetInstigator()",Invoke<Get<&CDamage::mInstigator>>},
    {"SetInstigator","CDamage:SetInstigator()",Invoke<Set<&CDamage::mInstigator>>},
    {"GetTarget","CDamage:GetTarget()",Invoke<Get<&CDamage::mTarget>>},
    {"SetTarget","CDamage:SetTarget()",Invoke<Set<&CDamage::mTarget>>}
};
} // namespace

LuaMetatableFactory& DamageMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::Damage};
    return factory;
}
DamageLuaBindings::DamageLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.CDamage",DamageMethods(),"CDamage") {
    CDamage::RegisterReflection();
    Entity::RegisterReflection();
    for (auto& entry:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,"CDamage",&DamageMethods()));
}

CDamage::CDamage() { damageCount.Update(1); }
CDamage::CDamage(Sim& sim)
    : CScriptObject(sim.mLua ? DamageMethods().Get(sim.mLua) : LuaObject{}) {
    damageCount.Update(1);
}
CDamage::CDamage(const CDamage& d)
    : CScriptObject(),mMethod(d.mMethod),mInstigator(d.mInstigator),mTarget(d.mTarget),
      mMinMaxRadius(d.mMinMaxRadius),mOrigin(CopyVector(d.mOrigin)),mAmount(gpg::LoadX87(d.mAmount)),
      mType(d.mType),mDamageFriendly(d.mDamageFriendly),mDamageNeutral(d.mDamageNeutral),
      mDamageSelf(d.mDamageSelf),mVector(CopyVector(d.mVector)) {
    damageCount.Update(1);
}
CDamage::~CDamage() {
    mTarget.Set(nullptr);
    mInstigator.Set(nullptr);
    damageCount.Update(-1);
}
int CDamage::InstanceCount() { return damageCount.Update(0); }
gpg::RType* CDamage::GetClass() const { return gpg::RTYPE_Of<CDamage>(); }
gpg::RRef CDamage::GetDerivedObjectRef() { return {this,GetClass()}; }

void CDamage::RegisterReflection() {
    CScriptObject::RegisterReflection();
    MINMAX_RegisterReflection();
    BOUNDS_RegisterReflection();
    static constexpr gpg::REnumValue values[]={
        {SINGLE_TARGET,"CDamage::SINGLE_TARGET"},
        {AREA_EFFECT,"CDamage::AREA_EFFECT"},
        {RING_EFFECT,"CDamage::RING_EFFECT"}
    };
    static detail::SerializedEnumInfo method(typeid(EMethod),"CDamage::EMethod",
        ".?AW4EMethod@CDamage@Moho@@","CDamage::",values,3);                  // 0x865900
    static BlueprintType<CDamage> type("CDamage",".?AVCDamage@Moho@@",[](auto& info) {
        info.template Base<CScriptObject>();                                  // 0x8682b0
        CDamage sample;
        auto field=[&](const char* name,auto& value) {
            auto offset=reinterpret_cast<std::uintptr_t>(&value)-reinterpret_cast<std::uintptr_t>(&sample);
            info.template Field<std::decay_t<decltype(value)>>(name,offset,nullptr,0);
        };
        field("Method",sample.mMethod);                                       // 0x865890
        field("MinMaxRadius",sample.mMinMaxRadius);
        field("Origin",sample.mOrigin);
        field("Amount",sample.mAmount);
        field("Type",sample.mType);
        field("DamageFriendly",sample.mDamageFriendly);
        field("DamageNeutral",sample.mDamageNeutral);
        field("DamageSelf",sample.mDamageSelf);
        field("Vector",sample.mVector);
    });
}
} // namespace Moho
