#include "EffectLua.h"
#include "EffectEnums.h"
#include "AbilityEffects.h"
#include "AniLuaInternal.h"
#include "EntityBoneLua.h"
#include "GameRules.h"
#include "ResourceId.h"
#include "RuntimeEffect.h"
#include "STIMap.h"
#include "LuaVectors.h"
#include "LuaFactory.h"
#include "Sim.h"
#include "SimLuaContext.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

IEffectManager& Effects(Sim& sim) {
    if (!sim.mEffects) throw LuaRuntimeError("Simulation has no effect manager");
    return *sim.mEffects;
}

const char* Blueprint(lua_State* L,int slot) {
    auto* name=lua_tostring(L,slot);
    if (!name) throw LuaRuntimeError("Expected an effect blueprint");
    return name;
}

int Push(lua_State* L,IEffect* effect) {
    if (!effect) return 0;
    if (!effect->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

template<bool follow> int AtEntity(lua_State* L) {                            // 0x752320, 0x752b00
    auto& sim=RequireLuaSimulation(L);
    auto& unit=*Entity::Require(L,1);
    int army=int(LuaEffectArmy(sim,LuaArgument(L,2)));
    if (follow) return Push(L,Effects(sim).CreateOnEntity(unit,Blueprint(L,3),army,true));
    return Push(L,Effects(sim).CreateAtEntity(unit,Blueprint(L,3),army,true));
}

template<bool attached> int AtBone(lua_State* L) {                            // 0x7534b0, 0x754b80
    auto& sim=RequireLuaSimulation(L);
    auto& unit=*Entity::Require(L,1);
    int bone=LuaBoneIndex(unit,LuaArgument(L,2));
    int army=int(LuaEffectArmy(sim,LuaArgument(L,3)));
    auto* bp=Blueprint(L,4);
    auto& manager=Effects(sim);
    if (!attached) return Push(L,manager.CreateDetached(unit,bone,bp,army,true));
    bool handle=lua_isnoneornil(L,5) || lua_toboolean(L,5);
    auto* effect=manager.CreateAttached(unit,bone,bp,army,handle);
    if (effect && !handle) return 1; // no push, return the last supplied argument
    return Push(L,effect);
}

int Emitters(lua_State* L) {                                                  // 0x752cc0
    auto& sim=RequireLuaSimulation(L);
    auto& unit=*Entity::Require(L,1);
    int army=int(LuaEffectArmy(sim,LuaArgument(L,2)));
    auto& manager=Effects(sim);
    if (!lua_istable(L,3)) throw LuaRuntimeError("Expected a table of emitter blueprints");
    bool handles=lua_toboolean(L,4);
    if (handles) lua_newtable(L);
    int result=lua_gettop(L),index=1;
    lua_pushnil(L);
    while (lua_next(L,3)) {
        auto* item=manager.CreateOnEntity(unit,Blueprint(L,-1),army,handles);
        if (handles && Push(L,item)) lua_rawseti(L,result,index++);
        lua_pop(L,1);
    }
    return 1;
}

template<bool Attached,bool Root=false>
int EmitterBatch(lua_State* L) {                                              // 0x7524e0, 0x753770, 0x754df0
    auto& sim=RequireLuaSimulation(L);
    auto& entity=*Entity::Require(L,1);
    constexpr int table=Root ? 3:4;
    const int bone=Root ? -1:LuaBoneIndex(entity,LuaArgument(L,2));
    const int army=int(LuaEffectArmy(sim,LuaArgument(L,table-1)));
    const bool handles=lua_toboolean(L,table+1);
    const float scale=lua_isnoneornil(L,table+2) ? -1.f:LuaArgument(L,table+2).ToNumber();
    gpg::Vector3 offset{};
    const bool supplied=!lua_isnoneornil(L,table+3);
    if (supplied) offset=SCR_ReadVector3(LuaObject(L,table+3));
    if (!lua_istable(L,table)) throw LuaRuntimeError("Expected a table of emitter blueprints");
    auto& manager=Effects(sim);
    if (handles) lua_newtable(L);
    const int result=lua_gettop(L);
    int index=1;
    lua_pushnil(L);
    while (lua_next(L,table)) {
        auto* name=Blueprint(L,-1);
        IEffect* item;
        if constexpr (Root) item=manager.CreateAtEntity(entity,name,army,handles);
        else if constexpr (Attached) item=manager.CreateAttached(entity,bone,name,army,handles);
        else item=manager.CreateDetached(entity,bone,name,army,handles);
        // A failed creation supplies no handle. Guard the parameter writes too.
        if (item) {
            if (handles && Push(L,item)) lua_rawseti(L,result,index++);
            if (scale>0.f) item->SetParameter(18,scale);
            if (supplied && HasCoordinates(offset)) {
                // The same offset is updated in place across this batch.
                offset.x+=item->Parameter(0);
                offset.y+=item->Parameter(1);
                offset.z+=item->Parameter(2);
                const float values[]{offset.x,offset.y,offset.z};
                item->SetParameters(0,values,3);
            }
        }
        lua_pop(L,1);
    }
    return 1; // Without handles the final supplied argument remains on top.
}

int LightParticle(lua_State* L) {                                            // 0x7530b0
    auto& entity=*Entity::Require(L,1);
    auto position=entity.WorldPose(LuaBoneIndex(entity,LuaArgument(L,2))).position;
    auto& sim=RequireLuaSimulation(L);
    int army=int(LuaEffectArmy(sim,LuaArgument(L,3)));
    float size=LuaArgument(L,4).ToNumber();
    float lifetime=LuaArgument(L,5).ToNumber();
    const char* texture=lua_tostring(L,6);
    const char* ramp=lua_tostring(L,7);
    Effects(sim).CreateLightParticle(position,texture?texture:"",ramp?ramp:"",size,lifetime,army);
    return 0;
}

int AtPosition(lua_State* L) {                                                // 0x754930
    auto& sim=RequireLuaSimulation(L);
    auto position=SCR_ReadVector3(LuaObject(L,1));
    auto direction=SCR_ReadVector3(LuaObject(L,2));
    int army=int(LuaEffectArmy(sim,LuaArgument(L,3)));
    return Push(L,Effects(sim).CreateAt(position,direction,Blueprint(L,4),army,true));
}

int AttachedBeam(lua_State* L) {                                              // 0x7540b0
    auto& sim=RequireLuaSimulation(L);
    BeamParameters p;
    p.entity=Entity::Require(L,1);
    p.bone=LuaBoneIndex(*p.entity,LuaArgument(L,2));
    p.army=int(LuaEffectArmy(sim,LuaArgument(L,3)));
    p.length=LuaArgument(L,4).ToNumber();
    p.thickness=LuaArgument(L,5).ToNumber();
    p.texture=Blueprint(L,6);
    return Push(L,Effects(sim).CreateCustomBeam(p));
}

int BeamToBone(lua_State* L) {                                                // 0x7543e0
    auto& sim=RequireLuaSimulation(L);
    auto& source=*Entity::Require(L,1);
    int first=LuaBoneIndex(source,LuaArgument(L,2));
    auto& dest=*Entity::Require(L,3);
    int last=LuaBoneIndex(dest,LuaArgument(L,4));
    BeamParameters p;
    p.army=int(LuaEffectArmy(sim,LuaArgument(L,5)));
    p.thickness=LuaArgument(L,6).ToNumber();
    p.texture=Blueprint(L,7);
    p.start=source.WorldPose(first).position;
    p.end=dest.WorldPose(last).position;
    return Push(L,Effects(sim).CreateCustomBeam(p));
}

int Trail(lua_State* L) {                                                     // 0x753e40
    auto& sim=RequireLuaSimulation(L);
    auto& entity=*Entity::Require(L,1);
    const int bone=LuaBoneIndex(entity,LuaArgument(L,2));
    const int army=int(LuaEffectArmy(sim,LuaArgument(L,3)));
    return Push(L,Effects(sim).CreateTrail(entity,bone,Blueprint(L,4),army,true));
}

RBeamBlueprint* LookupBeam(Sim& sim,const char* name) {
    if (!sim.mRules) throw LuaRuntimeError("Simulation has no beam catalog");
    return sim.mRules->FindBeam(RResId(name));
}

void Attach(CEffectInstance& beam,lua_State* L,int slot) {
    auto& entity=*Entity::Require(L,slot);
    int bone=LuaBoneIndex(entity,LuaArgument(L,slot+1));
    if (bone==-1) beam.Attach(entity);
    else beam.Attach(entity,bone);
}

template<bool OnEntity>
int BeamEmitter(lua_State* L) {                                               // 0x737cc0, 0x737e50
    auto& sim=RequireLuaSimulation(L);
    auto* bp=LookupBeam(sim,Blueprint(L,OnEntity ? 4:1));
    auto* beam=Effects(sim).CreateBeam(bp,LuaArgument(L,OnEntity ? 3:2).ToInteger());
    if constexpr (OnEntity) {
        // The original creates the beam before reading the attachment.
        if (beam) Attach(*beam,L,1);
    }
    return Push(L,beam);
}

int AttachBeamToEntity(lua_State* L) {                                        // 0x738960
    auto* beam=dynamic_cast<CEffectInstance*>(RequireScriptObject<IEffect>(L,1));
    if (!beam) throw LuaRuntimeError("Expected an effect instance");
    Attach(*beam,L,2); // the army argument is unused
    return 0;
}

template<bool Follow>
int Beam(lua_State* L) {                                                      // 0x738140, 0x738550
    auto& sim=RequireLuaSimulation(L);
    auto& a=*Entity::Require(L,1);
    int first=LuaBoneIndex(a,LuaArgument(L,2));
    auto& b=*Entity::Require(L,3);
    int last=LuaBoneIndex(b,LuaArgument(L,4));
    int army=LuaArgument(L,5).ToInteger(); // beam army is passed through unchanged
    auto* bp=LookupBeam(sim,Blueprint(L,6));
    if (!Follow) return Push(L,Effects(sim).CreateDetachedBeam(a,first,b,last,bp,army));
    return Push(L,Effects(sim).AttachBeam(a,first,b,last,bp,army));
}

CEffectImpl* Effect(lua_State* L) {
    return dynamic_cast<CEffectImpl*>(RequireScriptObject<IEffect>(L,1,true));
}
template<class Enum>
bool Slot(lua_State* L,int& index) {
    const char* name=lua_tostring(L,2);
    auto* type=static_cast<gpg::REnumType*>(gpg::RTYPE_Of<Enum>());
    return name && type->GetEnumValue(name,&index);
}

template<class Enum>
int Parameter(lua_State* L) {                                                 // 0x7503c0
    auto* item=Effect(L);
    if (!item) return 1;
    int index;
    if (!Slot<Enum>(L,index)) return 0;
    // The final enum value is a count. Do not let it or a cross-type
    // parameter overrun the physical parameter block.
    unsigned count=EFFECT_LASTPARAM;
    if (dynamic_cast<CEfxBeam*>(item)) count=BEAM_LASTPARAM;
    if (dynamic_cast<CEfxTrailEmitter*>(item)) count=TRAIL_LASTPARAM;
    if (unsigned(index)>=count) return 0;
    item->SetParameter(index,LuaArgument(L,3).ToNumber());
    return Push(L,item);
}
int ResizeCurve(lua_State* L) {                                               // 0x7508d0
    auto* item=Effect(L);
    if (!item) return 1;
    int index;
    if (!Slot<EEmitterCurve>(L,index)) return 0;
    auto* emitter=dynamic_cast<CEfxEmitter*>(item);
    if (!emitter) return 0;
    SEfxCurve value=*emitter->Curve(index);
    value.SetRange(0,LuaArgument(L,3).ToNumber());
    emitter->SetCurve(index,value);
    return Push(L,item);
}
int SetCurve(lua_State* L) {                                                  // 0x750b20
    auto* item=Effect(L);
    if (!item) return 1;
    int index;
    if (!Slot<EEmitterCurve>(L,index)) return 0;
    // The original starts with an empty key vector and indeterminate
    // extrema. Use zeroed extrema before inserting the single new key.
    SEfxCurve value{};
    value.Insert({0,LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()});
    if (auto* emitter=dynamic_cast<CEfxEmitter*>(item)) emitter->SetCurve(index,value);
    return Push(L,item);
}
int Scale(lua_State* L) {                                                      // 0x750740
    if (auto* item=Effect(L)) {
        item->SetParameter(18,float(lua_tonumber(L,2)));
        return Push(L,item);
    }
    return 1;
}
int Offset(lua_State* L) {                                                     // 0x750dc0
    if (auto* item=Effect(L)) {
        float p[3];
        for (unsigned i=0;i<3;++i) p[i]=item->Parameter(i)+float(lua_tonumber(L,i+2));
        item->SetParameters(0,p,3);
        return Push(L,item);
    }
    return 1;
}
int Destroy(lua_State* L) {                                                    // 0x751010
    if (auto* item=Effect(L)) item->Destroy();
    return 0;
}
const LuaBinding methods[]={
    {"SetBeamParam","effect:SetBeamParam('name', value)",Invoke<Parameter<EBeamParam>>},
    {"SetEmitterParam","effect:SetEmitterParam('name', value)returns the effect so you can chain calls like:\n"
        "    effect:SetEmitterParam('x',1):ScaleEmitter(3.7)",Invoke<Parameter<EEmitterParam>>},
    {"ScaleEmitter","effect:ScaleEmitter(param, scale)\nreturns the effect so you can chain calls like:\n"
        "    effect:SetEmitterParam('x',1):ScaleEmitter(3.7)",Invoke<Scale>},
    {"ResizeEmitterCurve","Effect:ResizeEmitterCurve(parameter, time_in_ticks)Resize the emitter curve to the number of ticks passed in.\n"
        "This is so if we change the lifetime of the emitter we can rescale some of the curves to match if needed.\n"
        "Arguably this should happen automatically to all curves but the original design was screwed up.\n\n"
        "returns the effect so you can chain calls like:\n"
        "    effect:SetEmitterParam('x',1):ScaleEmitter(3.7)",Invoke<ResizeCurve>},
    {"SetEmitterCurveParam","Effect:SetEmitterCurveParam(param_name, height, size)",Invoke<SetCurve>},
    {"OffsetEmitter","Effect:OffsetEmitter(x,y,z)",Invoke<Offset>},
    {"Destroy","Effect:Destroy()",Invoke<Destroy>},
};
const LuaBinding globals[]={
    {"CreateBeamEmitter","emitter = CreateBeamEmitter(blueprint,army)",Invoke<BeamEmitter<false>>},
    {"CreateBeamEmitterOnEntity","emitter = CreateBeamEmitterOnEntity(entity, tobone, army, blueprint )",
        Invoke<BeamEmitter<true>>},
    {"CreateBeamEntityToEntity","CreateBeamEntityToEntity(entity, bone, other, bone, army, blueprint)",Invoke<Beam<false>>},
    {"AttachBeamEntityToEntity","AttachBeamEntityToEntity(self, bone, other, bone, army, blueprint)",Invoke<Beam<true>>},
    {"AttachBeamToEntity","AttachBeamToEntity(emitter, entity, tobone, army )",Invoke<AttachBeamToEntity>},
    {"CreateEmitterAtEntity","CreateEmitterAtEntity(entity,army,emitter_bp_name)",Invoke<AtEntity<false>>},
    {"CreateEmittersAtEntity","CreateEmittersAtEntity( entity, army, table, [returnLuaObj = false], [scale], [offset] )",
        Invoke<EmitterBatch<false,true>>},
    {"CreateEmitterOnEntity","CreateEmitterOnEntity(entity,army,emitter_bp_name)",Invoke<AtEntity<true>>},
    {"CreateEmittersOnEntity","CreateEmittersOnEntity( entity, army, table, [returnLuaObj = false] )",Invoke<Emitters>},
    {"CreateLightParticle","CreateLightParticle(entity, bone, army, size, lifetime, textureName, rampName)",
        Invoke<LightParticle>},
    {"CreateAttachedEmitter","CreateAttachedEmitter( entity, bone, army, emitter_blueprint, [returnLuaObj = true] )",
        Invoke<AtBone<true>>},
    {"CreateAttachedEmitters","CreateAttachedEmitters( entity, bone, army, table, [returnLuaObj = false], [scale], [offset] )",
        Invoke<EmitterBatch<true>>},
    {"CreateTrail","CreateTrail(entity, bone, army, trail_blueprint)",Invoke<Trail>},
    {"CreateAttachedBeam","CreateAttachedBeam(entity, bone, army, length, thickness, texture_filename)",Invoke<AttachedBeam>},
    {"CreateBeamToEntityBone","CreateBeamToEntityBone(entity, bone, other, bone, army, thickness, texture_filename)",
        Invoke<BeamToBone>},
    {"CreateEmitterPositionVector","CreateEmitterPositionVector(position,vector,army,emitter_blueprint)",Invoke<AtPosition>},
    {"CreateEmitterAtBone","CreateEmitterAtBone(entity, bone, army, emitter_blueprint)",Invoke<AtBone<false>>},
    {"CreateEmittersAtBone","CreateEmittersAtBone( entity, bone, army, table, [returnLuaObj = false], [scale], [offset] )",
        Invoke<EmitterBatch<false>>},
};
} // namespace

EffectLuaBindings::EffectLuaBindings(LuaInitGroups& groups,Sim* sim) {
    Entity::RegisterReflection();
    RegisterRuntimeEffects();
    EFFECT_RegisterEnums();
    // 0x1077830 links this before the methods. The stock save script
    // indexes the shared prototype and its C callbacks through moho.
    mForms.emplace_back(std::make_unique<CScrLuaClassBinder>(
        groups.sim,"moho.IEffect",EffectPrototype(),"IEffect"));
    for (auto& entry:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,"IEffect",&EffectPrototype()));
    for (auto& entry:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,"<global>",nullptr,sim));
}
} // namespace Moho
