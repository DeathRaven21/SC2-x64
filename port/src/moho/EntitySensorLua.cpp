#include "EntitySensorLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "EntityIntel.h"
#include "EntityLua.h"
#include "EntitySpatial.h"
#include "LuaDiagnostic.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include <cmath>
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

EIntel Kind(lua_State* L,int slot=2) {                                                   // 0x77ffe0
    EIntel kind{};
    auto* name=LuaArgument(L,slot).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),name ? name:"");
    return kind;
}

CIntel& Sensors(Entity& e) {
    if (!e.mSpatial || !e.mSpatial->intel) throw LuaRuntimeError("Entity has no intel");
    return *e.mSpatial->intel;
}

// The shared display state has eight words. The first five describe the
// ordinary sensors. Cloak, radar stealth and sonar stealth have a different
// order here than in EIntel. Fields, jammer and spoof have no display word.
unsigned* Attribute(Entity& e,EIntel kind) {
    int index;
    switch (kind) {
    case INTEL_Vision: case INTEL_WaterVision: case INTEL_Radar:
    case INTEL_Sonar: case INTEL_Omni: index=int(kind)-1; break;
    case INTEL_RadarStealth: index=5; break;
    case INTEL_SonarStealth: index=6; break;
    case INTEL_Cloak: index=7; break;
    default: return nullptr;
    }
    return &e.mVariable.mAttributes.mWords[index];
}

void Changed(Entity& e) {
    if (e.mSim) e.mDirty.MoveToTailOf(&e.mSim->mDirty);
}

int InitIntel(lua_State* L) {                                                 // 0x7796e0
    auto& entity=*Entity::Require(L,1);
    auto& sim=RequireLuaSimulation(L);
    auto* recon=RequireLuaArmy(sim,{L,2}).GetRecon();
    auto kind=Kind(L,3);
    unsigned radius=0;
    if (lua_gettop(L)==4) {
        auto number=LuaArgument(L,4).ToNumber();
        // The x87 conversion truncates to a signed quadword and keeps
        // its low 32 bits. Explicit zero skips an ordinary sensor. Omitting
        // the optional argument follows the creation path even for zero.
        if (std::fabs(double(number))<9223372036854775808.0)
            radius=unsigned(static_cast<std::int64_t>(number));
        if (kind>=INTEL_Vision && kind<=INTEL_CloakField && !radius) return 0;
    }
    if (!recon || !entity.mSpatial) throw LuaRuntimeError("Missing entity intel context");
    auto& state=*entity.mSpatial;
    // Units normally borrow this from their lifecycle. A script-created
    // vision marker owns its sensors directly, as after a save restore.
    if (!state.intel) {
        auto owned=std::make_unique<CIntel>();
        owned->Create(sim,*recon,kind,radius);
        state.restoredIntel=std::move(owned);
        state.intel=state.restoredIntel.get();
    } else state.intel->Create(sim,*recon,kind,radius);
    state.intel->Move(entity.mVariable.mTransform28.position,sim.mTick);
    if (auto* word=Attribute(entity,kind)) *word=(*word&0x80000000u)|radius;
    Changed(entity);
    return 0;
}

int IsIntelEnabled(lua_State* L) {                                            // 0x778cb0
    auto& e=*Entity::Require(L,1);
    lua_pushboolean(L,Sensors(e).Enabled(Kind(L)));
    return 1;
}

template<bool enable> int Activate(lua_State* L) {                           // 0x778e50, 0x7790c0
    auto& e=*Entity::Require(L,1);
    auto kind=Kind(L);
    if constexpr (enable) Sensors(e).Enable(kind);
    else Sensors(e).Disable(kind);
    if (auto* word=Attribute(e,kind)) {
        if constexpr (enable) *word|=0x80000000u;
        else *word&=0x7fffffffu;
    }
    Changed(e);
    return 0;
}

int SetIntelRadius(lua_State* L) {                                            // 0x779330
    auto& e=*Entity::Require(L,1);
    auto kind=Kind(L);
    float value=LuaArgument(L,3).ToNumber();
    unsigned radius=value>0 && value<2147483648.f ? unsigned(value):0;
    Sensors(e).SetRadius(kind,radius);
    if (auto* word=Attribute(e,kind)) *word=(*word&0x80000000u)|radius;        // 0x68bf40
    Changed(e);
    return 0;
}

int GetIntelRadius(lua_State* L) {                                            // 0x779540
    auto& e=*Entity::Require(L,1);
    auto* word=Attribute(e,Kind(L));
    lua_pushnumber(L,word ? float(*word&0x7fffffffu):0.f);                     // 0x68beb0
    return 1;
}

int SetIntelPersistenceDelay(lua_State* L) {                                  // 0x779a40
    auto& e=*Entity::Require(L,1);
    auto kind=Kind(L);
    float value=LuaArgument(L,3).ToNumber();
    Sensors(e).SetDelay(kind,value>0 ? value:0.f);
    Changed(e); // Even a channel without an allocated position handle notifies the sim.
    return 0;
}

int GetIntelPersistenceDelay(lua_State* L) {                                  // 0x779c30
    auto& e=*Entity::Require(L,1);
    auto kind=Kind(L);
    lua_pushnumber(L,Sensors(e).Delay(kind));
    return 1;
}

const LuaBinding methods[]={
    {"IsIntelEnabled","IsIntelEnabled(type)",Invoke<IsIntelEnabled>},
    {"EnableIntel","EnableIntel(type)",Invoke<Activate<true>>},
    {"DisableIntel","Intel:DisableIntel(type)",Invoke<Activate<false>>},
    {"SetIntelRadius","SetRadius(type,radius)",Invoke<SetIntelRadius>},
    {"GetIntelRadius","GetIntelRadius(type)",Invoke<GetIntelRadius>},
    {"InitIntel","InitIntel(army,type,<radius>)",Invoke<InitIntel>},
    {"SetIntelPersistenceDelay","SetIntelPersistenceDelay(type,delay)",Invoke<SetIntelPersistenceDelay>},
    {"GetIntelPersistenceDelay","GetIntelPersistenceDelay(type)",Invoke<GetIntelPersistenceDelay>},
};
} // namespace

EntitySubclassBindings::EntitySubclassBindings(LuaInitGroups& g)
    : mProjectile(g.sim,"moho.projectile_methods",ProjectileMethods(),"Projectile"),
      mUnit(g.sim,"moho.unit_methods",UnitMethods(),"Unit"),
      mProjectileBase(g.sim,ProjectileMethods(),EntityMethods(),"Projectile","derived from Entity"),
      mUnitBase(g.sim,UnitMethods(),EntityMethods(),"Unit","derived from Entity"),
      mPropBase(g.sim,PropMethods(),EntityMethods(),"Prop","derived from Entity"),
      mProp(g.sim,"moho.prop_methods",PropMethods(),"Prop") {}

EntitySensorBindings::EntitySensorBindings(LuaInitGroups& groups) {
    Entity::RegisterReflection();
    SIM_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
}
} // namespace Moho
