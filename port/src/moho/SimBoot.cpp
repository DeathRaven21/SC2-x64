#include "SimBoot.h"
#include "LuaCallObserver.h"
#include "AiSkirmishGlobalUtility.h"
#include "ArmyImpl.h"
#include "CAiBrain.h"
#include "LaunchInfo.h"
#include "LuaTable.h"
#include "ScriptState.h"
#include "SimulationMap.h"
#include "GameRules.h"
#include <algorithm>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject Global(lua_State* L,const char* name) {
    lua_pushstring(L,name);
    lua_rawget(L,LUA_GLOBALSINDEX);
    LuaObject callback(L,-1);
    lua_pop(L,1);
    return callback;
}

void Created(lua_State* L,CArmyImpl& army,unsigned index) {                   // 0x885bc0
    int top=lua_gettop(L);
    auto callback=Global(L,"OnCreateArmyBrain");
    if (!callback.Push()) return;
    lua_pushnumber(L,float(index+1));
    if (!army.GetBrain() || !army.GetBrain()->Table().Push()) lua_pushnil(L);
    lua_pushstring(L,army.mConstant.mArmyName.c_str());
    lua_pushstring(L,army.mConstant.mPlayerName.c_str());
    // 0x8790b2 catches lua_RuntimeError and continues with the next army.
    // The protected call has already isolated the callback's error value.
    LuaCallback(L,4,0,"OnCreateArmyBrain");
    lua_settop(L,top);
}
} // namespace

AiSkirmishGlobalUtility& SimBoot::EnsureSkirmish() {
    if (!mSim.mSkirmish) {
        mSkirmish=AiSkirmishGlobalUtility::Create(mSim);
        mSim.mSkirmish=mSkirmish.get();
    }
    return *mSim.mSkirmish;
}

void SimBoot::ClearArmies() {
    for (std::size_t i=0;i<mArmies.size();++i) {
        mArmies[i].reset();
        if (i<mSim.mArmies.size()) mSim.mArmies[i]=nullptr;
    }
    mArmies.clear();
    mSim.mArmies.clear();
}

void SimBoot::ClearSkirmish() {
    if (mSim.mSkirmish==mSkirmish.get()) mSim.mSkirmish=nullptr;
    mSkirmish.reset();
}

void SimBoot::CreateArmies(const std::vector<ArmyLaunchInfo>& launch,
                           const std::vector<LuaObject>& setup,const LuaObject& options) {
    if (!mArmies.empty() || std::any_of(mSim.mArmies.begin(),mSim.mArmies.end(),
                                        [](const SimArmy* a){ return a!=nullptr; }))
        throw std::logic_error("simulation already has armies");
    if (launch.size()!=setup.size())
        throw std::invalid_argument("army launch and setup counts differ");
    mArmies.reserve(launch.size());
    mSim.mArmies.resize(launch.size());
    try {
        for (unsigned i=0;i<launch.size();++i) {
            auto army=CArmyImpl::Create(mSim,i,launch[i],setup[i],options,i==mSim.mFocusArmy);
            army->GetBrain()->SetSkirmishOwner(mSkirmish);
            mSim.mArmies[i]=army.get();
            mArmies.push_back(std::move(army));
            Created(mSim.mLua,*mArmies.back(),i);
        }
    } catch (...) {
        ClearArmies();
        ClearSkirmish();
        throw;
    }
}

void SimBoot::InitializePrebuiltUnits(const LuaObject& options) {
    auto flag=LuaRawField(options,"PrebuiltUnits");
    if (LuaIsNil(flag)) return;
    const char* text=flag.PushArgument().ToString();
    bool enabled=text && std::string(text)=="On";
    lua_pop(flag.State(),1);
    if (!enabled) return;
    for (auto* army:mSim.mArmies) {
        if (!army || army->mConstant.mCivilian) continue;
        auto callback=Global(mSim.mLua,"InitializePrebuiltUnits");
        try {
            callback.Call(army->mConstant.mArmyName.c_str());
        } catch (const LuaRuntimeError&) {
            // The handler at 0x879364 resumes the prebuild loop.
        }
    }
}
} // namespace Moho
