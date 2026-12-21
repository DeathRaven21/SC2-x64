#include "EntityAnimationLua.h"
#include "AniLuaInternal.h"
#include "Entity.h"
#include "EntityLua.h"
#include "EntityOrnament.h"
#include "GameRules.h"
#include "ResourceManager.h"
#include "ScaResource.h"
#include "Sim.h"
#include <algorithm>

namespace Moho {
namespace {
using ani_lua::Invoke;

auto Find(Entity& entity,unsigned id) {
    auto& list=entity.mVariable.mUserAnimations;
    return std::find_if(list.begin(),list.end(),[id](auto& a) { return a.mId==id; });
}

int Add(lua_State* L) {                                                       // 0x776950
    auto& entity=*Entity::Require(L,1);
    auto* name=LuaArgument(L,2).ToString();
    if (!name) return 0;
    float rate=lua_gettop(L)>=3?LuaArgument(L,3).ToNumber():1.f;
    bool looping=lua_gettop(L)>=3 && LuaArgument(L,4).ToBoolean();
    auto* resources=static_cast<ResourceFactoryHost*>(LuaBindingContext(L));
    if (!resources) resources=&ResourceManager::Get();
    auto id=AddUserThreadAnimation(entity,*resources,name,rate,looping);
    if (!id) return 0;
    lua_pushnumber(L,float(int(id)));
    return 1;
}

unsigned Id(lua_State* L) {
    float id=LuaArgument(L,2).ToNumber();
    return id>=-0x1p63f && id<0x1p63f?unsigned(static_cast<long long>(id)):0;
}

int AttachMesh(lua_State* L) {                                               // 0x776100
    auto& entity=*Entity::Require(L,1);
    auto* path=LuaArgument(L,2).ToString();
    int bone=entity.FindBone(LuaArgument(L,3).ToString());
    float scale=LuaArgument(L,4).ToNumber();
    auto* rules=entity.mSim?entity.mSim->mRules:nullptr;
    auto* mesh=rules?rules->FindMesh(RResId(path?path:"")):nullptr;
    // The x86 wrapper tests for zero, then converts the handle as a signed
    // integer. A failed mesh lookup consequently returns -1 to Lua.
    auto id=AddOrnament(entity,mesh,bone,scale);
    if (!id) return 0;
    lua_pushnumber(L,float(int(id)));
    return 1;
}
int RemoveMesh(lua_State* L) {                                               // 0x776380
    auto& entity=*Entity::Require(L,1);
    RemoveOrnament(entity,Id(L));
    return 0;
}

int Remove(lua_State* L) {                                                    // 0x776bd0
    auto& entity=*Entity::Require(L,1);
    RemoveUserThreadAnimation(entity,Id(L));
    return 0;
}
int Rate(lua_State* L) {                                                      // 0x776d60
    auto& entity=*Entity::Require(L,1);
    SetUserThreadAnimationRate(entity,Id(L),LuaArgument(L,3).ToNumber());
    return 0;
}
int Loop(lua_State* L) {                                                      // 0x776f60
    auto& entity=*Entity::Require(L,1);
    SetUserThreadAnimationLooping(entity,Id(L),LuaArgument(L,3).ToBoolean());
    return 0;
}

const LuaBinding methods[]={
    {"AttachOrnament","Entity:AttachOrnament(meshBlueprintID, bone, uniformScale)",Invoke<AttachMesh>},
    {"RemoveOrnament","Entity:RemoveOrnament(ornamentID)",Invoke<RemoveMesh>},
    {"AddUserThreadAnimation","Entity:AddUserThreadAnimation(animation, [rate], [looping])",Invoke<Add>},
    {"RemoveUserThreadAnimation","Entity:RemoveUserThreadAnimation(animID)",Invoke<Remove>},
    {"SetUserThreadAnimationRate","Entity:SetUserThreadAnimationRate(animID, rate)",Invoke<Rate>},
    {"SetUserThreadAnimationLooping","Entity:SetUserThreadAnimationLooping(animID, looping)",Invoke<Loop>}
};
} // namespace

unsigned AddUserThreadAnimation(Entity& entity,ResourceFactoryHost& resources,const char* name,
                                float rate,bool looping) {                      // 0x75f910
    return AddUserThreadAnimation(entity,GetScaResource(resources,name),rate,looping);
}

unsigned AddUserThreadAnimation(Entity& entity,const std::shared_ptr<RScaResource>& clip,
                                float rate,bool looping) {                      // 0x75f9d0
    if (!clip) return 0;
    static unsigned nextId=0;                                                  // 0x18f8f94, simulation thread
    auto id=++nextId;
    entity.mVariable.mUserAnimations.push_back({clip,id,unsigned(entity.mSim->mTick),rate,looping});
    return id;
}

bool SetUserThreadAnimationRate(Entity& entity,unsigned id,float rate) {          // 0x75fad0
    auto it=Find(entity,id);
    if (it==entity.mVariable.mUserAnimations.end()) return false;
    it->mRate=rate;
    return true;
}

bool SetUserThreadAnimationLooping(Entity& entity,unsigned id,bool looping) {      // 0x75fb10
    auto it=Find(entity,id);
    if (it==entity.mVariable.mUserAnimations.end()) return false;
    it->mLooping=looping;
    return true;
}

bool RemoveUserThreadAnimation(Entity& entity,unsigned id) {                    // 0x75fb40
    auto it=Find(entity,id);
    auto& list=entity.mVariable.mUserAnimations;
    if (it==list.end()) return false;
    list.erase(it);
    return true;
}

EntityAnimationLuaBindings::EntityAnimationLuaBindings(LuaInitGroups& groups,ResourceFactoryHost* host) {
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods(),host));
}
} // namespace Moho
