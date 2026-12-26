#include "MotorLua.h"
#include "AniLuaInternal.h"
#include "EntityLua.h"
#include "MotorArchive.h"

namespace Moho {
LuaMetatableFactory& FallMethods() {                                           // 0x784270
    static LuaMetatableFactory methods{LuaSaveSlot::Fall};
    return methods;
}
LuaMetatableFactory& SinkMethods() {                                           // 0x785490
    static LuaMetatableFactory methods{LuaSaveSlot::Sink};
    return methods;
}

namespace {
using ani_lua::Invoke;
int FallDown(lua_State* L) {                                                   // 0x783c50
    auto* actor=Entity::Require(L,1);
    // The original accepts the advertised direction and force, but only
    // Whack sets the motor's heading, angular speed and uproot flag.
    auto motor=std::make_unique<MotorFallDown>();
    motor->Initialize(FallMethods().Get(L));                                  // 0x783250
    if (!motor->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    actor->SetMotion(std::move(motor));
    return 1;
}

int Whack(lua_State* L) {                                                      // 0x783e00
    auto* motor=RequireScriptObject<MotorFallDown>(L,1);                        // 0x7843d0
    gpg::Vector3 dir{LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()};
    motor->Push(dir,LuaArgument(L,5).ToNumber(),LuaArgument(L,6).ToBoolean());
    lua_settop(L,1);
    return 1;
}

int SinkAway(lua_State* L) {                                                   // 0x7850d0
    auto* actor=Entity::Require(L,1);
    const float speed=LuaArgument(L,2).ToNumber();
    auto motor=std::make_unique<MotorSinkAway>();
    motor->Initialize(SinkMethods().Get(L));                                  // 0x784a90
    motor->mSpeed=speed;
    if (!motor->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    actor->SetMotion(std::move(motor));
    return 1;
}

const LuaBinding fall{"FallDown","Entity:FallDown(dx,dy,dz,force) -- start falling down",Invoke<FallDown>};
const LuaBinding whack{"Whack","MotorFallDown:Whack(nx,ny,nz,f,dobreak)",Invoke<Whack>};
const LuaBinding sink{"SinkAway","Entity:SinkAway(vy) -- sink into the ground",Invoke<SinkAway>};
} // namespace

MotorLuaBindings::MotorLuaBindings(LuaInitGroups& groups)
    : mFall(groups.sim,fall,"Entity",&EntityMethods()),
      mClass(groups.sim,"moho.MotorFallDown",FallMethods(),"MotorFallDown"),
      mWhack(groups.sim,whack,"MotorFallDown",&FallMethods()),
      mSink(groups.sim,sink,"Entity",&EntityMethods()) {
    MOTOR_RegisterReflection();
}
} // namespace Moho
