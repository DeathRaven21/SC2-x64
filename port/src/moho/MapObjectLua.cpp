#include "MapObjectLua.h"
#include "AimMath.h"
#include "AniLuaInternal.h"
#include "Camera.h"
#include "DecalBuffer.h"
#include "DrawBounds.h"
#include "EntityOrnament.h"
#include "EntityBoneLua.h"
#include "LuaVectors.h"
#include "LuaFactory.h"
#include "Prop.h"
#include "PropCreate.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "SimResources.h"
#include "SimulationControl.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using ani_lua::Invoke;

const char* Text(LuaArgument arg) {
    auto* text=arg.ToString();
    if (!text) throw LuaRuntimeError("Expected a map object name");
    return text;
}

int ReturnObject(lua_State* L,CScriptObject* object) {
    if (!object || !object->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int CreatePropHPR(lua_State* L) {                                             // 0x8095b0
    auto& sim=RequireLuaSimulation(L);
    LuaStack args(L);
    auto* name=Text(args[1]);
    gpg::Vector3 point{args[2].ToNumber(),args[3].ToNumber(),args[4].ToNumber()};
    constexpr float radians=0.01745329238474369f;
    auto axes=OrnamentAxes(args[5].ToNumber()*radians,args[6].ToNumber()*radians,
                           args[7].ToNumber()*radians);
    VTransform pose{draw::RotationFromMatrix(axes),point};
    return ReturnObject(L,CreateProp(sim,name,pose,1,true));
}

int CreatePropLua(lua_State* L) {                                              // 0x809930
    auto& sim=RequireLuaSimulation(L);
    VTransform pose{{1,0,0,0},SCR_ReadVector3(LuaObject(L,1))};
    return ReturnObject(L,CreateProp(sim,Text(LuaArgument(L,2)),pose,1,true));
}

// Numeric army arguments can name slots outside the live vector. Nonpositive
// numbers and values of other types represent decals with no owner.
gpg::Vector3 Horizontal(gpg::Vector3 v) {
    double length=draw::Sqrt(v.x*v.x+v.z*v.z);
    if (!(length>0)) return {};
    float scale=1.f/float(length);
    return {v.x*scale,0.f*scale,v.z*scale};
}

// Script positions are decal centers. The buffer stores the corner along
// the negative horizontal X and Z axes and the negated world heading.
CDecalHandle* PlaceDecal(Sim& sim,SDecalInfo& info,const VTransform& pose,
                         float duration) {                                   // 0x750040
    auto* decals=SIM_Control(sim).decals;
    if (!decals) throw LuaRuntimeError("Simulation has no decal buffer");
    if (duration>0) {
        float ticks=std::floor(duration*10.f);
        int delta=ticks<0x1p31f ? int(ticks):std::numeric_limits<int>::min();
        info.mExpires=unsigned(sim.mTick)+unsigned(delta);
    }
    auto axes=draw::RotationAxes(pose.rotation);
    auto right=Horizontal(axes.row[0]),forward=Horizontal(axes.row[2]);
    info.mPosition=pose.position-right*info.mSize.x*.5f-forward*info.mSize.z*.5f;
    info.mRotation={0,-float(draw::AimHeading(pose.rotation)),0};
    return decals->Add(info);
}

int OptionalInt(LuaArgument arg,int fallback) {
    return !arg.IsPresent() || arg.IsNil() ? fallback:arg.ToInteger();
}

// CreateSplat is the one-texture, limited-visibility variant. Only
// CreateDecal returns the handle. Both headings are already in radians.
template<bool splat>
int MapDecal(lua_State* L) {                                                 // 0x7512a0, 0x751860
    auto& sim=RequireLuaSimulation(L);
    LuaStack args(L);
    args.SetTop(splat ? 10:12);
    auto center=SCR_ReadVector3(LuaObject(L,1));
    float half=args[2].ToNumber()*.5f;
    float s=float(draw::Sine(half)),c=float(draw::Cosine(half));
    VTransform pose{{c,0.f*s,s,0.f*s},center};
    SDecalInfo info;                                                          // 0x7569a0
    info.mTextures[0]=Text(args[3]);
    info.mLimitedVisibility=splat;
    float depth=1;
    if constexpr (splat) info.mSortOrder=unsigned(OptionalInt(args[9],0));
    else {
        info.mTextures[1]=Text(args[4]);
        info.mType=Text(args[5]);
        depth=float(OptionalInt(args[11],1));
        info.mSortOrder=unsigned(OptionalInt(args[12],1));
    }
    constexpr int first=splat ? 4:6;
    info.mSize={args[first].ToNumber(),depth,args[first+1].ToNumber()};
    info.mLodParam=args[first+2].ToNumber();
    float duration=args[first+3].ToNumber();
    info.mArmy=LuaEffectArmy(sim,args[first+4]);
    auto* item=PlaceDecal(sim,info,pose,duration);
    return splat ? 0:ReturnObject(L,item);
}

// The actual stack is entity, local offset, bone, then the texture and
// dimensions. Keep the original help string even though it omits the entity.
int CreateSplatOnBone(lua_State* L) {                                         // 0x751d80
    auto& sim=RequireLuaSimulation(L);
    auto& entity=*Entity::Require(L,1);
    LuaStack args(L);
    gpg::Vector3 offset{};
    if (!args[2].IsNil()) offset=SCR_ReadVector3(LuaObject(L,2));
    int bone=LuaBoneIndex(entity,args[3]);
    SDecalInfo info;
    info.mTextures[0]=Text(args[4]);
    info.mLimitedVisibility=true;
    info.mSize={args[5].ToNumber(),1,args[6].ToNumber()};
    info.mLodParam=args[7].ToNumber();
    auto duration=args[8].ToNumber();
    info.mArmy=LuaEffectArmy(sim,args[9]);
    auto pose=entity.WorldPose(bone);
    pose.position=pose.rotation.Rotate(offset)+pose.position;
    PlaceDecal(sim,info,pose,duration);
    return 0;
}

int DestroyDecal(lua_State* L) {                                               // 0x751150
    if (auto* decal=RequireScriptObject<CDecalHandle>(L,1,true)) {
        auto* buffer=SIM_Control(RequireLuaSimulation(L)).decals;
        if (!buffer) throw LuaRuntimeError("Simulation has no decal buffer");
        buffer->Destroy(decal);
    }
    return 0;
}
const LuaBinding destroy{"Destroy","DecalHandle:Destroy()",Invoke<DestroyDecal>};

const LuaBinding globals[]={
    {"CreatePropHPR","blueprint, x, y, z, heading, pitch, roll",Invoke<CreatePropHPR>},
    {"CreateProp","CreateProp(location,prop_blueprint_id)",Invoke<CreatePropLua>},
    {"CreateDecal","handle = CreateDecal(position, heading, textureName1, textureName2, type, "
                   "sizeX, sizeZ, lodParam, duration, army, [depth], [sortorder])",Invoke<MapDecal<false>>},
    {"CreateSplat","CreateSplat(position, heading, textureName, sizeX, sizeZ, lodParam, duration, "
                   "army, [sortorder])",Invoke<MapDecal<true>>},
    {"CreateSplatOnBone","CreateSplatOnBone(boneName, offset, textureName, sizeX, sizeZ, lodParam, duration, army)\n"
                         "Add a splat to the game at an entity bone position and heading.",
                         Invoke<CreateSplatOnBone>},
};
} // namespace

MapObjectLuaBindings::MapObjectLuaBindings(LuaInitGroups& groups,Sim* sim) {
    CDecalHandle::RegisterReflection();
    Prop::RegisterReflection();
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,ISimResources::Binding(),
                        "<global>",nullptr,sim ? sim->mResources:nullptr));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,destroy,"CDecalHandle",
                        &CDecalHandle::Factory(),sim));
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
    mForms.emplace_back(std::make_unique<CScrLuaClassBinder>(                 // 0x1081410
        groups.sim,"moho.CDecalHandle",CDecalHandle::Factory(),"CDecalHandle"));
}
} // namespace Moho
