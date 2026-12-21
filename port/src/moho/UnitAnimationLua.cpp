#include "UnitAnimationLua.h"
#include "AniLuaInternal.h"
#include "AnimTree.h"
#include "BuilderArm.h"
#include "EntityClass.h"
#include "LuaDiagnostic.h"
#include "SerializedEnum.h"
#include "Sim.h"
#include "SimLuaContext.h"
#include "Unit.h"
#include "UnitAnimationMap.h"

namespace Moho {
namespace {
using ani_lua::Invoke;
unsigned Layer(lua_State* L,int slot) {                                     // 0x7d8680
    EAnimPackType layer{};
    const char* name=lua_tostring(L,slot);
    if (!name) throw LuaRuntimeError("Missing animation layer");
    LuaSetEnum(L,gpg::REF_MakeDynamic(&layer),name);
    return unsigned(layer);
}

template<bool kill> int ManipulatorsForBone(lua_State* L) {                  // 0x7c3440, 0x7c3800
    auto* actor=Unit::Require(L,1)->mActor.get();
    if (!actor) return 0;
    LuaArgument bone(L,2);
    auto change=[&](auto selector) {
        if constexpr (kill) actor->DestroyForBone(selector);
        else actor->SetBoneEnabled(selector,LuaArgument(L,3).ToBoolean());
    };
    if (bone.IsNumber()) change(bone.ToInteger());
    else if (auto* name=bone.ToString()) change(name);
    return 0;
}

int KillManipulator(lua_State* L) {                                           // 0x7c3630
    auto* unit=Unit::Require(L,1);
    auto* manipulator=RequireScriptObject<IAniManipulator>(L,2);
    if (unit->mActor) unit->mActor->Destroy(manipulator);
    // The original returns the top argument left on the stack.
    return 1;
}

int SendEvent(lua_State* L) {                                                 // 0x7c3b40
    auto* unit=Unit::Require(L,1);
    auto* detail=lua_gettop(L)==3 ? lua_tostring(L,3) : nullptr;
    auto* name=lua_tostring(L,2);
    if (unit->mUnitAnimation && name && *name)
        unit->mUnitAnimation->Dispatch(name,-1,detail,-1);
    return 0;
}

int PushPack(lua_State* L) {                                                  // 0x7c3cd0
    auto* unit=Unit::Require(L,1);
    auto* state=lua_tostring(L,2);
    auto* asset=lua_tostring(L,3);
    unsigned layer=Layer(L,4);
    auto* rules=RequireLuaSimulation(L).mRules;
    if (state && *state && asset && *asset && unit->mAnimationMap && rules)
        unit->mAnimationMap->Bind(state,asset,layer,*rules);
    return 0;
}

int PushSet(lua_State* L) {                                                   // 0x7c3f40
    auto* unit=Unit::Require(L,1);
    if (!lua_istable(L,2)) return 0;
    unsigned layer=Layer(L,3);
    if (!unit->mAnimationMap) return 0;
    auto* rules=RequireLuaSimulation(L).mRules;
    if (!rules) throw LuaRuntimeError("No animation catalog");
    lua_pushnil(L);
    while (lua_next(L,2)) {
        if (lua_isstring(L,-1)) {
            // Converting a numeric key in place would invalidate lua_next.
            lua_pushvalue(L,-2);
            auto* key=lua_tostring(L,-1);
            auto* asset=lua_tostring(L,-2);
            if (key && *key && asset && *asset)
                unit->mAnimationMap->Bind(key,asset,layer,*rules);
            lua_pop(L,1);
        }
        lua_pop(L,1);
    }
    return 0;
}

int PopPack(lua_State* L) {                                                   // 0x7c42e0
    auto* unit=Unit::Require(L,1);
    auto* name=lua_tostring(L,2);
    unsigned layer=Layer(L,3);
    if (unit->mAnimationMap && name && *name) unit->mAnimationMap->Clear(name,layer);
    return 0;
}

int PopSet(lua_State* L) {                                                    // 0x7c44d0
    auto* unit=Unit::Require(L,1);
    unsigned layer=Layer(L,2);
    if (unit->mAnimationMap) unit->mAnimationMap->Clear(layer);
    return 0;
}

const LuaBinding boneMethods[]={
    {"EnableManipulators","Unit:EnableManipulators([string boneName | int boneIndex], bool Enable)",Invoke<ManipulatorsForBone<false>>},
    {"KillManipulator","Kill a specific manipulator held by a script object",Invoke<KillManipulator>},
    {"KillManipulators","Unit:KillManipulators([boneName|boneIndex])",Invoke<ManipulatorsForBone<true>>},
};

const LuaBinding methods[]={
    {"SendAnimEvent","SendAnimEvent(event, [arg])",Invoke<SendEvent>},
    {"PushAnimPack","PushAnimPack(stateName, animPackName, override)",Invoke<PushPack>},
    {"PushAnimSet","PushAnimSet(animSet, override)",Invoke<PushSet>},
    {"PopAnimPack","PopAnimPack(stateName, override)",Invoke<PopPack>},
    {"PopAnimSet","PopAnimSet(override)",Invoke<PopSet>},
};
} // namespace

UnitManipulatorBindings::UnitManipulatorBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& method:boneMethods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods()));
}

UnitAnimationLuaBindings::UnitAnimationLuaBindings(LuaInitGroups& groups,Sim* simulation) {
    Unit::RegisterReflection();
    static constexpr gpg::REnumValue names[]={{EAPT_Base,"EAPT_Base"},{EAPT_Override,"EAPT_Override"}};
    static detail::SerializedEnumInfo layer(typeid(EAnimPackType),"EAnimPackType",
        ".?AW4EAnimPackType@Moho@@","EAPT_",names,std::size(names));               // 0x71c310, 0x71c3d0
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Unit",&UnitMethods(),simulation));
}
} // namespace Moho
