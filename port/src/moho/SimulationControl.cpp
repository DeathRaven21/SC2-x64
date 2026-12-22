#include "SimulationControl.h"
#include "SimSyncVector.h"
#include "LuaCallObserver.h"
#include "CommandDecoder.h"
#include "CommandControl.h"
#include "EntityScript.h"
#include "CAiBrain.h"
#include <cstring>
#include <cstdlib>
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "GameRules.h"
#include "LuaUtility.h"
#include "LuaVectorMath.h"
#include "PropCreate.h"
#include "ResearchQueue.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "SimLog.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitWarp.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>
extern "C" {
#include "lua.h"
}

namespace Moho {
namespace {
[[noreturn]] void Missing(const char* operation) {
    throw std::logic_error(operation);
}

struct StackGuard {
    lua_State* L;
    int top=lua_gettop(L);
    ~StackGuard() { lua_settop(L,top); }
};

void PushData(lua_State* L,const LuaObject& value) {
    if (!value.PushArgument(L).IsPresent()) lua_pushnil(L);
}
} // namespace

void SimControlActions::Terminated(SimArmy& army,unsigned sender) {            // 0x80fb30
    auto& players=army.mVariable.mSetC0;
    players.Remove(sender);
    if (players.empty()) {
        if (auto* brain=army.GetBrain()) CallEntityMethod(*brain,"AbandonedByPlayer");
    }
}
void SimControlActions::Quit(SimArmy& army,unsigned sender) {                   // 0x80fb70
    Terminated(army,sender);
}
void SimControlActions::Issue(SimArmy& army,const SArmyCommand& cmd) {        // 0x810de0
    if (cmd.mType==ARMYCOMMAND_Ability) army.ActivateAbility(cmd);
}
bool SimControlActions::HasResearch(unsigned) { Missing("FindResearchCommand"); }
void SimControlActions::Research(const SResearchCommand&,bool) { Missing("IssueResearchCommand"); }
void SimControlActions::CreateProp(const char*,const VTransform&,float,bool,bool) { Missing("CreateProp"); }
void SimControlActions::WarpUnit(Unit& unit,const VTransform& pose) { WarpUnitToPose(unit,pose); }

SimControlState& SIM_Control(Sim& sim) {
    if (!sim.mControl) sim.mControl=std::make_shared<SimControlState>();
    auto& state=*sim.mControl;
    while (state.players.size()<sim.mConsole.mNames.size())
        state.players.push_back({unsigned(state.players.size()),0});
    return state;
}

const draw::Camera* Sim::DebugCamera() const {
    if (mControl && !mControl->mCameras.empty()) return &mControl->mCameras.front();
    return mDebugCamera;
}

SimControlActions& SimControlState::Actions() {
    static SimControlActions defaults;
    return actions ? *actions : defaults;
}

void SimulationCommandSink::CommandSourceTerminated() {
    auto& s=mSim;
    auto& control=SIM_Control(s);
    unsigned sender=s.mConsole.mSender;
    SIM_Log(s,"Command source %s terminated tick %d\n",SIM_CommandSender(s),s.mTick);
    s.mSync.Update(&sender,4);
    s.mSync.Update(&s.mTick,4);
    if (unsigned(s.mPausedBy)==sender) Resume();
    if (s.mRequestState==4 || s.mRequestState==1 || s.mRequestState==5) {
        if (s.mRequestTarget==sender) s.mRequestState=3;
        else if (s.mRequestSource!=0) {
            ++control.rounds;
            s.mRequestState=3;
        }
    }
    for (size_t i=0;i<s.mArmies.size();++i) {
        auto* army=s.mArmies[i];
        if (army && army->mVariable.mSetC0.Contains(sender))
            control.Actions().Terminated(*army,sender);
    }
}

void SimulationCommandSink::CheckSync(const SimChecksum& checksum,unsigned beat) {
    unsigned sender=mSim.mConsole.mSender;
    unsigned age=mSim.mBeat-beat;
    if (sender==0xff || age==0 || age>128) return;
    auto& state=SIM_Control(mSim);
    auto& local=state.history[beat&127];
    if (local==checksum) return;
    AppendSyncDiscrepancy(state.discrepancies,{local,checksum,beat,sender});
    state.traceEnabled=false;
    state.trace.clear();
}

void SimulationCommandSink::Pause() {
    unsigned sender=mSim.mConsole.mSender;
    if (mSim.mPausedBy!=-1 || sender==0xff) return;
    auto& count=SIM_Control(mSim).players.at(sender).pauses;
    if (!count) return;
    if (count>0) --count;
    mSim.mPausedBy=int(sender);
}

void SimulationCommandSink::Resume() {
    if (mSim.mConsole.mSender!=0xff) mSim.mPausedBy=-1;
}

void SimulationCommandSink::QuitGame() {
    auto& s=mSim;
    unsigned sender=s.mConsole.mSender;
    if (sender==0xff) return;
    SIM_Log(s,"QuitGame %s beat %d tick %d\n",SIM_CommandSender(s),s.mBeat,s.mTick);
    for (size_t i=0;i<s.mArmies.size();++i) {
        auto* army=s.mArmies[i];
        if (army && army->mVariable.mSetC0.Contains(sender))
            SIM_Control(s).Actions().Quit(*army,sender);
    }
}

void SimulationCommandSink::RequestBet() {
    auto& s=mSim;
    unsigned sender=s.mConsole.mSender;
    if (sender==0xff) return;
    SIM_Log(s,"RequestBet %s beat %d tick %d\n",SIM_CommandSender(s),s.mBeat,s.mTick);
    auto& control=SIM_Control(s);
    unsigned id=control.players.at(sender).id;
    if (!control.betsEnabled || (s.mRequestSource!=0xff && s.mRequestSource!=id) ||
        s.mRequestState!=0) return;
    s.mRequestSource=id;
    s.mRequestTarget=0xff;
    for (auto& p:control.players) {
        if (p.id==id) continue;
        s.mRequestTarget=p.id;
        s.mRequestState=1;
    }
}

void SimulationCommandSink::RespondToBet(bool accept) {
    auto& s=mSim;
    unsigned sender=s.mConsole.mSender;
    if (sender==0xff) return;
    SIM_Log(s,"RequestBet %s beat %d tick %d\n",SIM_CommandSender(s),s.mBeat,s.mTick);
    auto& control=SIM_Control(s);
    unsigned id=control.players.at(sender).id;
    if (!control.betsEnabled || s.mRequestState!=5 || s.mRequestTarget!=id) return;
    s.mRequestTarget=0xff;
    if (accept) {
        ++control.rounds;
        s.mRequestSource=id;
        s.mRequestState=2;
    } else {
        s.mRequestSource=0xff;
        s.mRequestState=3;
        if (control.rounds==1) control.betsEnabled=false;
        else QuitGame();
    }
}

void SimulationCommandSink::SingleStep() {
    if (mSim.mPausedBy!=-1 && mSim.mConsole.mSender!=0xff) mSim.mSingleStep=true;
}

void SimulationCommandSink::CreateUnit(unsigned armyIndex,const RResId& id,
                                        const SCoordsVec2& p,float heading) {
    if (!SIM_CheckCheats(mSim) || armyIndex>=mSim.mArmies.size()) return;
    auto* army=mSim.mArmies[armyIndex];
    if (!army || army->mVariable.mUnknown160 || !mSim.mRules) return;
    auto* bp=mSim.mRules->FindUnit(id);
    if (!bp) return;
    auto rot=draw::AxisAngle({0,1,0},gpg::LoadX87(heading));
    SUnitCreationData unit(*army,*bp,VTransform::Load(rot,{p.x,0,p.z}));
    unit.mFlag25=false;
    if (!mSim.mSpawn) Missing("SimSpawnService");
    mSim.mSpawn->CreateUnit(unit,true);
}

void SimulationCommandSink::CreateProp(const char* name,const gpg::Vector3& p) {
    if (!SIM_CheckCheats(mSim)) return;
    VTransform pose{{1,0,0,0},p};
    if (auto* actions=SIM_Control(mSim).actions) actions->CreateProp(name,pose,1,true,false);
    else Moho::CreateProp(mSim,name,pose,1,true);
}

void SimulationCommandSink::DestroyEntity(EntId id) {
    auto* e=mSim.mEntities ? mSim.mEntities->Find(id) : nullptr;
    if (e && CanControl(mSim,*e)) MarkDestroyed(*e);
}

void SimulationCommandSink::WarpEntity(EntId id,const VTransform& pose) {
    if (!SIM_CheckCheats(mSim)) return;
    auto* e=mSim.mEntities ? mSim.mEntities->Find(id) : nullptr;
    if (!e) return;
    auto value=VTransform::Load(pose);
    if (auto* unit=e->AsUnit()) SIM_Control(mSim).Actions().WarpUnit(*unit,value);
    else e->SetPose(value);
}

void ToggleUnitScriptBit(Unit& unit,int index) {
    auto& v=unit.mUnitVariable;
    auto mask=1u<<(unsigned(index)&31);
    if (!(v.mAttributes.mToggleCaps&mask)) return;
    if (unit.HasState(14)) {
        auto* parent=unit.mParent.Get();
        if (parent && parent->HasCategory("TRANSPORTATION")) return;
    }
    v.mUnknown1C=int(unsigned(v.mUnknown1C)^mask);
    if (auto* L=unit.Table().State()) {
        StackGuard guard{L};
        lua_pushnumber(L,index);
        LuaObject arg(L,-1);
        std::vector<LuaObject> result;
        unit.Call(v.mUnknown1C&mask?"OnScriptBitSet":"OnScriptBitClear",result,arg);
    }
    unit.mVariable.mUnknown116=true;
}

void SimulationCommandSink::UnitCommand(EntId id,const char* name,const char* value) {
    auto* e=mSim.mEntities ? mSim.mEntities->Find(id) : nullptr;
    if (!e || !CanControl(mSim,*e) || e->mVariable.mUnknown115) return;
    auto* unit=e->AsUnit();
    if (!unit) return;
    auto& v=unit->mUnitVariable;
    auto& flags=v.mFlags68;
    auto match=[&](const char* key) { return _stricmp(name,key)==0; };
    bool on=_stricmp(value,"true")==0;
    bool valid=on || _stricmp(value,"false")==0;
    if (match("SetFireState")) {
        UNIT_RegisterEnums();
        EFireState fire=FIRESTATE_Mix;
        auto ref=gpg::REF_MakeDynamic(&fire);
        ref.mType->SetLexical(ref,value);
        if (unsigned(fire)<=2 && v.mAttributes.mFireState!=fire) {             // 0x79c5c0
            v.mAttributes.mFireState=fire;
            e->mVariable.mUnknown116=true;
        }
    } else if (match("SetAutoMode")) {
        if (valid) flags[0]=on;                                                // 0x798fe0
    } else if (match("SetAutoSurfaceMode")) {
        if (valid) flags[1]=on;                                                // 0x798ff0
    } else if (match("SetRepeatQueue")) {
        if (valid) {                                                          // 0x7990f0
            if (flags[8]!=on) CallEntityMethod(*e,on?"OnStartRepeatQueue":"OnStopRepeatQueue");
            flags[8]=on;
            e->mVariable.mUnknown116=true;
        }
        flags[9]=true;
    } else if (match("SetPaused")) {
        if (valid) SetCommandPaused(*unit,on);
        else flags[4]=true;
    } else if (match("CustomName")) {
        v.mUnknown78[0]=value;                                                // 0x794810
    } else if (match("ToggleScriptBit")) {                                    // 0x799140
        ToggleUnitScriptBit(*unit,std::atoi(value));
    } else if (match("PlayNoStagingPlatformsVO") || match("PlayBusyStagingPlatformsVO")) {
        if (auto* brain=unit->mArmy ? unit->mArmy->GetBrain() : nullptr)
            CallEntityMethod(*brain,match("PlayNoStagingPlatformsVO")
                             ?"OnPlayNoStagingPlatformsVO":"OnPlayBusyStagingPlatformsVO");
    }
}

void SimulationCommandSink::IssueResearchCommand(const SResearchCommand& command,bool clear) {
    unsigned sender=mSim.mConsole.mSender;
    if (sender==0xff || command.mId.value>>24!=sender) return;
    if (auto* db=mSim.mResearchCommands) {
        if (!db->Find(command.mId)) RESEARCH_IssueCommand(mSim,command,clear);
        return;
    }
    auto& actions=SIM_Control(mSim).Actions();
    if (!actions.HasResearch(command.mId.value)) actions.Research(command,clear);
}

void SimulationCommandSink::IssueArmyCommand(const SArmyCommand& command) {
    unsigned sender=mSim.mConsole.mSender;
    if (sender!=0xff && command.mSender==sender && command.mArmy<mSim.mArmies.size() &&
        mSim.mArmies[command.mArmy])
        SIM_Control(mSim).Actions().Issue(*mSim.mArmies[command.mArmy],command);
}

void SimulationCommandSink::ExecuteLua(const char* name,const LuaObject& data) {
    if (!SIM_CheckCheats(mSim) || !mSim.mLua) return;
    auto* L=mSim.mLua;
    StackGuard guard{L};
    lua_getglobal(L,name);
    PushData(L,data);
    LuaCallback(L,1,0,name);
}

void SimulationCommandSink::SimCallback(const char* name,const LuaObject& data,const BVIntSet& ids) {
    auto* L=mSim.mLua;
    if (!L) return;
    StackGuard guard{L};
    if (ids.empty()) lua_pushnil(L);
    else {
        lua_newtable(L);
        int n=1;
        for (auto i=ids.GetNext(~0u);i!=ids.Max();i=ids.GetNext(i)) {
            auto* e=mSim.mEntities ? mSim.mEntities->Find({i}) : nullptr;
            auto* unit=e ? e->AsUnit() : nullptr;
            if (!unit) continue;
            PushData(L,unit->Table());
            lua_rawseti(L,-2,n++);
        }
    }
    int selected=lua_gettop(L);
    auto mod=LuaImport(L,"/lua/sim/SimCallbacks.lua");
    if (!mod.Push() || !lua_istable(L,-1)) return;
    lua_getfield(L,-1,"DoCallback");
    lua_pushstring(L,name);
    PushData(L,data);
    lua_pushvalue(L,selected);
    LuaCallback(L,3,0,name);
}
} // namespace Moho
