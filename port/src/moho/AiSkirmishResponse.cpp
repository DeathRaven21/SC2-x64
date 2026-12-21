#include "AiSkirmishEvent.h"
#include "AiSkirmishStrategicManager.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "CAiBrain.h"
#include "CommandControl.h"
#include "IssueImmediate.h"
#include "EntityScript.h"
#include "LuaDiagnostic.h"
#include "LuaTable.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitCommand.h"
#include "SkirmishBlueprint.h"
#include "gpg/Log.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct ResponseTable {
    lua_State* state;
    int top;

    ResponseTable(CAiBrain& brain,const RAiSkirmishResponseBlueprint& spec)
        : state(brain.mSim->mLua),top(lua_gettop(state)) {
        auto table=LuaNil(state);
        spec.CopyResponseData(table);
        if (!table.Push() || !lua_istable(state,-1)) {
            lua_settop(state,top);
            throw LuaRuntimeError("missing skirmish response table");
        }
    }
    ~ResponseTable() { lua_settop(state,top); }

    LuaObject At(int index) const {
        lua_rawgeti(state,top+1,index);
        LuaObject out(state,-1);
        lua_pop(state,1);
        return out;
    }
    std::string String(int index) const {
        lua_rawgeti(state,top+1,index);
        const auto* text=lua_tostring(state,-1);
        if (!text) throw LuaRuntimeError("expected skirmish response string");
        std::string out(text);
        lua_pop(state,1);
        return out;
    }
    float Number(int index) const {
        lua_rawgeti(state,top+1,index);
        float out=float(lua_tonumber(state,-1));
        lua_pop(state,1);
        return out;
    }
};
} // namespace

void AiFactorySkirmishManager::HalfBakeExperimental() {
    for (auto* entity:mUnits.mMembers) {
        auto* unit=entity ? entity->AsUnit():nullptr;
        if (!unit || unit->IsDead() || !unit->HasCategory("EXPERIMENTALFACTORY")) continue;
        auto* ability=FindUnitAbility(*unit,"halfbake");
        if (!ability || !ability->mEnabled || !ability->CanActivate(unit->mSim->mTick)) continue;
        CommandUnits members;
        members.Insert(unit);
        SUnitCommand command(UNITCOMMAND_Ability);
        auto* state=unit->mSim->mLua;
        if (!state) throw std::logic_error("missing skirmish ability VM");
        lua_newtable(state);
        lua_pushliteral(state,"halfbake");
        lua_setfield(state,-2,"AbilityId");
        command.mData=LuaObject(state,-1);
        lua_pop(state,1);
        UNIT_IssueImmediateCommand(*unit->mSim,command,members);
    }
}

void AiSkirmishResponse::Apply() {
    auto* strategy=mBrain->GetStrategicManager();
    switch (mBlueprint->mResponseType) {
    case ESKIRMISHRESPONSE_ChangeSpending: {
        ResponseTable data(*mBrain,*mBlueprint);
        ESkirmishResourceType storage=ESKIRMISHRES_Defense;
        EEconResource resource=ECON_ENERGY;
        SKIRMISH_RegisterEnums();
        ECON_RegisterReflection();
        LuaSetEnum(data.state,gpg::REF_MakeDynamic(&storage),data.String(1).c_str());
        float amount=data.Number(2);
        LuaSetEnum(data.state,gpg::REF_MakeDynamic(&resource),data.String(3).c_str());
        auto how=data.String(4);
        // Both tokens dispatch to the same method at 0x935053 and 0x9350b3.
        if (how=="Percent" || how=="Cap") strategy->SetPercent(storage,resource,amount);
        else gpg::LOG_Printf("*AI Debug: invalid change type for response named - %s, Incorrect type given = '%s', Valid choices are 'Percent' or 'Cap'",
                             mBlueprint->mBlueprintId.c_str(),how.c_str());
        if (mBlueprint->mAnnounceResponse) strategy->PrintResourceData();
        break;
    }
    case ESKIRMISHRESPONSE_SetFlag: {
        ResponseTable data(*mBrain,*mBlueprint);
        strategy->mFlags[data.String(1)]=true;
        break;
    }
    case ESKIRMISHRESPONSE_ResearchNeed: {
        ResponseTable data(*mBrain,*mBlueprint);
        int count=int(lua_objlen(data.state,data.top+1));
        for (int i=1;i<=count;++i)
            CallEntityMethod(*mBrain,"AiSkirmishResearchNeed",data.At(i));
        break;
    }
    case ESKIRMISHRESPONSE_HalfBakeExperimental: {
        auto* initial=strategy->FindBase("INITIAL");
        if (!initial) throw std::logic_error("missing initial skirmish base");
        initial->mState->mFactories->HalfBakeExperimental();
        break;
    }
    case ESKIRMISHRESPONSE_ClearResourceExpansionBase:
        strategy->ClearResourceExpansionBase();
        break;
    case ESKIRMISHRESPONSE_StartResourceExpansionBase:
        strategy->StartResourceExpansionBase();
        break;
    default: break;
    }
}
} // namespace Moho
