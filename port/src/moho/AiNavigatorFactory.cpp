#include "AiNavigator.h"
#include "CAiBrain.h"
#include "InstanceCounter.h"
#include "LuaFactory.h"
#include "LuaUtility.h"
#include "NavigationAgent.h"
#include "SimArmy.h"
#include "Unit.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter navigators{"class Moho::CAiNavigatorImpl"};                   // 0x664920

LuaObject Prototype(Unit& unit) {                                             // 0x6604b0
    auto* state=unit.mSim ? unit.mSim->mLua:nullptr;
    if (!state) throw std::logic_error("unit navigator requires the simulation Lua state");
    auto module=LuaImport(state,"/lua/sim/Navigator.lua");
    if (!module.Push()) return {};
    if (!lua_istable(state,-1)) {
        lua_pop(state,1);
        return {};
    }
    lua_pushliteral(state,"Navigator");
    lua_rawget(state,-2);                                                       // 0x518180
    bool fallback=lua_isnil(state,-1);
    LuaObject result(state,-1);
    lua_pop(state,2);
    if (fallback) result=AiNavigatorMethods().Get(state);                     // 0x664cb0
    return result;
}
} // namespace

const LuaFactory& AiNavigatorMethods() {
    static LuaMetatableFactory factory;                                       // 0x1577cf4
    return factory;
}

CAiNavigatorImpl::CAiNavigatorImpl() : CTask(nullptr) {                       // 0x6603f0
    navigators.Update(1);
}

CAiNavigatorImpl::CAiNavigatorImpl(Unit& unit)                                 // 0x660260
    : CTask(nullptr),CScriptObject(Prototype(unit)),mUnit(&unit) {
    auto* brain=unit.mArmy ? unit.mArmy->GetBrain():nullptr;
    auto* stage=brain ? brain->mTaskStages[0]:nullptr;
    if (!stage) throw std::logic_error("unit navigator requires an army navigation stage");
    if (auto* a=unit.mNavigationAgent) a->mMotionFlags&=~1u;
    stage->NewThread(this,false);
    navigators.Update(1);
}

CAiNavigatorImpl::~CAiNavigatorImpl() { navigators.Update(-1); }              // 0x660770
int CAiNavigatorImpl::InstanceCount() { return navigators.Update(0); }
int CAiNavigatorImpl::Execute() { throw std::logic_error("navigator task lacks a concrete driver"); }

gpg::RType* CAiNavigatorImpl::GetClass() const { return gpg::RTYPE_Of<CAiNavigatorImpl>(); }
gpg::RRef CAiNavigatorImpl::GetDerivedObjectRef() { return {this,GetClass()}; }

void CAiNavigatorImpl::PushTable(lua_State* L) const {                         // 0x660620
    if (!Table().PushArgument(L).IsPresent()) lua_pushnil(L);
}

std::unique_ptr<IAiNavigator> CreateAiNavigatorLand(Unit& unit) {
    return std::make_unique<CAiNavigatorLand>(unit);
}
std::unique_ptr<IAiNavigator> CreateAiNavigatorAir(Unit& unit) {
    return std::make_unique<CAiNavigatorAir>(unit);
}
} // namespace Moho
