#include "CAiBrain.h"
#include "AiBrainLua.h"
#include "AiBrainSkirmishState.h"
#include "EntityScript.h"
#include "LuaFactory.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "SimArmy.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject Prototype(Sim* sim) {                                               // 0x62bee0
    if (!sim || !sim->mLua) throw LuaRuntimeError("AI brain requires a simulation script state");
    auto* state=sim->mLua;
    auto imported=LuaImport(state,"/lua/sim/aibrain.lua");
    if (!imported.Push()) return {};
    LuaObject module(state,-1);
    lua_pop(state,1);
    auto prototype=LuaRawField(module,"AIBrain");
    if (LuaIsNil(prototype)) {
        gpg::LOG_Printf("Can't find AIBrain, using CAiBrain directly");
        return AiBrainMethods().Get(state);
    }
    return prototype;
}
} // namespace

CAiBrain::CAiBrain(SimArmy& army)
    : CScriptObject(Prototype(army.GetSim())),mArmy(&army),mSkirmish(std::make_unique<AiBrainSkirmishState>()) {
    mSkirmish->mPersonality=std::make_unique<CAiPersonality>(*army.GetSim());
    mPersonality=mSkirmish->mPersonality.get();
    mSim=army.GetSim();
    for (int i=0;i<6;++i) {
        mSkirmish->mStages[i]=std::make_unique<CTaskStage>();
        mTaskStages[i]=mSkirmish->mStages[i].get();
    }
    mSkirmish->mPersonality->LoadTemplate();
}

void CAiBrain::OnCreate() {
    if (!mArmy || !mSim || !mSim->mLua) throw LuaRuntimeError("unbound AI brain");
    auto* L=mSim->mLua;
    lua_pushstring(L,mArmy->GetCreateArgument() ? mArmy->GetCreateArgument():"None");
    LuaObject argument(L,-1);
    lua_pop(L,1);
    CallEntityMethod(*this,mArmy->IsHuman() ? "OnCreateHuman":"OnCreateAI",argument);
}

void CAiBrain::OnSpawnPreBuiltUnits() { CallEntityMethod(*this,"OnSpawnPreBuiltUnits"); }

void CAiBrain::SetSkirmishOwner(std::unique_ptr<AiSkirmishGlobalUtility>& owner) {
    mSkirmish->mGlobalOwner=&owner;
}
} // namespace Moho
