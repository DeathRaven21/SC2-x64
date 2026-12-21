#include "CommandFeedback.h"
#include "AniLuaInternal.h"
#include "AniPose.h"
#include "BatchCache.h"
#include "DrawMath.h"
#include "GlyphRenderer.h"
#include "LuaUtility.h"
#include "GameRules.h"
#include "MeshBlueprint.h"
#include "ProjectileBlueprint.h"
#include "STIEntityInfo.h"
#include "ScaResource.h"
#include "ScmFactory.h"

namespace Moho {
namespace {
std::optional<std::string> Text(lua_State* L,const char* key) {
    lua_getfield(L,1,key);
    std::optional<std::string> result;
    if (const char* value=lua_tostring(L,-1)) result=value;
    lua_pop(L,1);
    return result;
}

int AddBlip(lua_State* L) {                                                   // 0xa593a0,0xa59410
    auto* feedback=static_cast<CommandFeedback*>(LuaBindingContext(L));
    if (!feedback->rules || !lua_istable(L,1)) return 0;
    CommandBlip b;
    b.mesh=Text(L,"MeshName").value_or("");
    lua_getfield(L,1,"UniformScale");
    if (!lua_isnil(L,-1)) b.scale=float(lua_tonumber(L,-1));
    lua_pop(L,1);
    b.blueprint=Text(L,"BlueprintId").value_or("");
    lua_getfield(L,1,"Position");
    int i=0;
    for (auto* part:{&b.position.x,&b.position.y,&b.position.z}) {
        lua_pushinteger(L,++i);
        lua_gettable(L,-2);
        *part=float(lua_tonumber(L,-1));
        lua_pop(L,1);
    }
    lua_pop(L,1);
    b.texture=Text(L,"TextureName").value_or("");
    b.animation=Text(L,"AnimName");
    auto id=feedback->Add(b,float(lua_tonumber(L,2)));
    lua_pushnumber(L,float(int(id)));
    return 1;
}

int Texture(lua_State* L) {                                                   // 0xa59730,0xa597a0
    auto* feedback=static_cast<CommandFeedback*>(LuaBindingContext(L));
    const char* path=lua_tostring(L,1);
    auto scale=lua_isnoneornil(L,2)?1.f:float(lua_tonumber(L,2));
    auto color=lua_isnoneornil(L,3)?~0u:unsigned(lua_tointeger(L,3));
    gpg::Vector3 pos{float(lua_tonumber(L,4)),float(lua_tonumber(L,5)),float(lua_tonumber(L,6))};
    auto id=feedback->AddTexture(L,path?path:"",scale,color,pos,float(lua_tonumber(L,7)),
                                 float(lua_tonumber(L,8)),float(lua_tonumber(L,9)));
    lua_pushnumber(L,float(int(id)));
    return 1;
}

int Remove(lua_State* L) {                                                    // 0xa59bd0,0xa59c40
    unsigned id=lua_isnoneornil(L,1)?~0u:unsigned(lua_tointeger(L,1));
    static_cast<CommandFeedback*>(LuaBindingContext(L))->Remove(id);
    return 0;
}

const LuaBinding functions[]={
    {"AddCommandFeedbackBlip","AddCommandFeedbackBlip(meshInfoTable, duration)",
        ani_lua::Invoke<AddBlip>},                                             // 0xa593b0
    {"AddCommandFeedback","AddCommandFeedback( texturename, scale, color, positionX, positionY, positionZ, rotateSpeed, rotationMax, duration)",
        ani_lua::Invoke<Texture>},                                             // 0xa59740
    {"RemoveCommandFeedback","RemovePersistentCommandFeedback(ID)",
        ani_lua::Invoke<Remove>},                                              // 0xa59be0
};
} // namespace

CommandFeedbackLuaBindings::CommandFeedbackLuaBindings(LuaInitGroups& groups,CommandFeedback& owner) {
    for (auto& entry:functions)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,entry,"<global>",nullptr,&owner));
}

unsigned CommandFeedback::Add(const CommandBlip& input,float duration) {
    FeedbackMarker entry;
    entry.id=++mNext;
    entry.createdAt=tick;
    entry.position=input.position;
    if (!input.mesh.empty()) {
        entry.scale=input.scale;
        entry.mesh=GetScmResource(mResources,input.mesh.c_str());
        entry.texture=input.texture;
    } else {
        auto* prop=rules?rules->FindProp(RResId(input.blueprint.c_str())):nullptr;
        if (!prop) throw std::runtime_error("command feedback requires a prop blueprint");
        auto* visual=rules->FindMesh(prop->mDisplay.mMeshBlueprint);
        entry.visual=visual;
        entry.scale=prop->mDisplay.mUniformScale;
        if (visual && !visual->mLODs.empty())
            entry.mesh=GetScmResource(mResources,visual->mLODs.front().mMeshName.c_str());
        // The renderer flag tests pointer presence. Actual pose construction
        // also tests the first character at 0xa58c46.
        entry.animated=input.animation.has_value();
        if (entry.mesh && entry.animated && !input.animation->empty()) {
            entry.pose=std::make_shared<CAniPose>(entry.scale,entry.mesh);
            auto sca=GetScaResource(mResources,input.animation->c_str());
            entry.pose->SyncUserAnimations({{sca,0,tick,1,true}});
        }
    }
    if (!entry.mesh) throw std::runtime_error("command feedback requires a mesh");
    entry.duration=duration;
    entry.lifetimeTicks=duration*10.f;
    auto id=entry.id;
    mMarkers.push_back(std::move(entry));                                      // 0xa5a0a0,0xa5a0e0
    if (created) created(mMarkers.back());
    return id;
}

void CommandFeedback::InitTechnique(lua_State* L) {
    auto module=LuaImport(L,"/lua/ui/game/commandresources.lua");
    int top=lua_gettop(L);
    if (module.Push() && lua_istable(L,-1)) {
        lua_getfield(L,-1,"commandTextureParams");
        if (lua_istable(L,-1)) {
            lua_getfield(L,-1,"ren_CommandFeedbackTechnique");
            if (auto* name=lua_tostring(L,-1)) CommandFeedbackTechnique=name;
        }
    }
    lua_settop(L,top);
    mInitialized=true;
}

unsigned CommandFeedback::AddTexture(lua_State* L,const char* path,float scale,unsigned color,
                                      gpg::Vector3 position,float speed,float limit,float duration) {
    if (!rules) return 0;
    if (!mInitialized) InitTechnique(L);
    FeedbackMarker entry;
    entry.id=++mNext;
    entry.sprite=textures ? textures->File(path,1) : BatchTextureCache::Get().File(mResources,path,1);
    entry.texture=path;
    entry.color=color;
    entry.position=position;
    entry.scale=scale;
    entry.rotateSpeed=speed;
    entry.rotationMax=limit;
    entry.duration=duration;
    mMarkers.push_back(std::move(entry));
    return mNext;
}

void CommandFeedback::Remove(unsigned id) {
    // A manual removal drops the list entry only. Time-based expiry also
    // calls the scene object's deleting destructor.
    mMarkers.remove_if([id](const auto& marker) { return marker.id==id; });
}

void CommandFeedback::Advance(float seconds) {
    std::list<FeedbackMarker> removed;
    for (auto it=mMarkers.begin();it!=mMarkers.end();) {
        it->age+=seconds;
        if (it->rotateSpeed>0) {
            it->angle=it->age*it->rotateSpeed*3.14159274f;
            if (it->rotationMax>0 && it->angle>it->rotationMax) it->angle=it->rotationMax;
        }
        if (it->duration>0 && it->age>it->duration) {
            auto dying=it++;
            removed.splice(removed.end(),mMarkers,dying);                     // 0xa59d60
        } else ++it;
    }
    // Release scene objects after unlinking them all. A renderer callback
    // may remove a different marker or issue a fresh one.
    if (expired)
        for (const auto& m:removed)
            if (m.mesh) expired(m);
}

void CommandFeedback::DrawTextures(IGlyphRenderer& batch) const {
    for (const auto& m:mMarkers) {
        if (m.mesh) continue;
        batch.SetTexture(m.sprite);
        float radius=m.scale*10.f;
        float s=float(draw::Sine(.5f*m.angle));
        draw::Rotation yaw{float(draw::Cosine(.5f*m.angle)),0,s,0};
        auto vertex=[&](float x,float z,float u,float v) {
            auto offset=yaw.Rotate({x,0,z});
            return TextureVertex{{m.position.x+offset.x,m.position.y+.02f,m.position.z+offset.z},
                                 m.color,{u,v}};
        };
        batch.DrawQuad(vertex(-radius,-radius,0,0),vertex(radius,-radius,1,0),
                       vertex(radius,radius,1,1),vertex(-radius,radius,0,1));
    }
}
} // namespace Moho
