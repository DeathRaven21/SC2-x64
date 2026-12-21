#include "ResearchTask.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "CommandCosts.h"
#include "EntityScript.h"
#include "InstanceCounter.h"
#include "LuaTable.h"
#include "LuaFactory.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "SimEconomy.h"
#include <cstdint>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter researchTasks{"class Moho::CResearchTask"};                   // 0x8bf420

LuaObject CostRecord(const LuaObject& data,int boost) {
    if (boost<=1) return data;
    auto boosts=LuaRawField(data,"BOOSTS");
    if (!LuaIsTable(boosts)) return {};
    auto* L=boosts.State();
    boosts.Push();
    lua_rawgeti(L,-1,boost-1);
    LuaObject result(L,-1);
    lua_pop(L,2);
    return result;
}

float Read(const LuaObject& record,const char* key) {
    auto value=LuaRawField(record,key);
    if (!value.State()) return 0;
    float number=value.PushArgument().ToNumber();
    lua_pop(value.State(),1);
    return number;
}

int Delay(float seconds) {
    // The x87 path truncates to a signed 64-bit integer then retains the low
    // word. For invalid conversions FISTP stores 0x8000000000000000.
    double ticks=double(seconds)*10.;
    return ticks>=-0x1p63 && ticks<0x1p63 ? int(std::int64_t(ticks)):0;
}
} // namespace

int CResearchTask::InstanceCount() { return researchTasks.Update(0); }
CResearchTask::CResearchTask() : CTask(nullptr) { researchTasks.Update(1); }
CResearchTask::CResearchTask(SimArmy* army,Sim* sim)
    : CTask(nullptr),mArmy(army),mSim(sim) { researchTasks.Update(1); }
CResearchTask::CResearchTask(CResearchTask& parent)
    : CTask(parent.mThread),mArmy(parent.mArmy),mSim(parent.mSim),mResultOut(&parent.mResult) {
    researchTasks.Update(1);
    parent.mResult=EResearchResult{};
}
CResearchTask::~CResearchTask() { researchTasks.Update(-1); }

std::unique_ptr<IResearchDispatch> MakeResearchDispatch(SimArmy& army) {
    return std::make_unique<IResearchDispatchImpl>(army);
}

ArmyResearchState::ArmyResearchState(SimArmy& army)
    : mOwner(army),mQueue(std::make_unique<CResearchQueue>(&army)) {
    if (army.mResearchQueue || army.mResearchDispatch)
        throw std::logic_error("army already has a research queue or dispatch");
    army.mResearchQueue=mQueue.get();
    try {
        mDispatch=MakeResearchDispatch(army);
        army.mResearchDispatch=mDispatch.get();
    } catch (...) {
        army.mResearchQueue=nullptr;
        throw;
    }
}

ArmyResearchState::~ArmyResearchState() {                                     // 0x80e1ba..0x80e208
    mQueue->Clear();
    mOwner.mResearchQueue=nullptr;
    mQueue.reset();
    mOwner.mResearchDispatch=nullptr;
    mDispatch.reset();
}

IResearchDispatchImpl::IResearchDispatchImpl(SimArmy& army)
    : CResearchTask(&army,army.GetSim()),mQueue(army.mResearchQueue) {
    Start();
}

void IResearchDispatchImpl::Start() {
    if (!mSim || !mQueue || mThread)
        throw std::logic_error("invalid research dispatch startup");
    mSim->mStage994.NewThread(this,false);
    mQueue->Subscribe(*this);
}

IResearchDispatchImpl::~IResearchDispatchImpl() {
    Unsubscribe();
    if (mThread) mThread->RemoveAllTasks();
}

int IResearchDispatchImpl::Execute() {
    if (mPopNext) {
        mPopNext=false;
        mQueue->PopFront();
    }
    if (mQueue->Commands().empty()) return 1;
    auto* command=mQueue->Front();
    mPopNext=true;
    mResult=EResearchResult{};
    // A missing definition would be dereferenced by the original child.
    // Retire that order without charging, flag changes or Lua notifications.
    if (command && command->Type()==RESEARCHCOMMAND_AddResearch &&
        mArmy->FindResearch(command->mConstant.mWord4))
        new CResearchScriptTask(*this,command);                               // 0x8c26a0, thread-owned
    return kTaskAgain;
}

void IResearchDispatchImpl::OnEvent(EResearchQueueStatus event) {
    if (event==2 || event==3) {
        Wake(0,true);
        mPopNext=false;
    }
}

CResearchScriptTask::CResearchScriptTask(CResearchTask& parent,CResearchCommand* command)
    : CResearchTask(parent),mCommand(command),mDuration(5) {
    // The original fetches the head again even though it receives a command.
    mCommand=mArmy->mResearchQueue->Front();
    mCommand->Subscribe(*this);
    auto* economy=mArmy->GetEconomy();
    mTech=mCommand->mConstant.mWord4;
    auto table=ResearchTable(*mSim);
    auto* def=Definition();
    if (!def) throw std::logic_error("research task lacks a technology");
    mName=def->mName;
    mData=LuaRawField(table,mName.c_str());
    auto wip=LuaRawField(mData,"WIP");
    bool workInProgress=false;
    if (wip.State()) {
        workInProgress=wip.PushArgument().ToBoolean();
        lua_pop(wip.State(),1);
    }
    unsigned boost=mCommand->mConstant.mWord8;
    auto record=CostRecord(mData,int(boost));
    const float seconds=Read(record,"TIME");
    const float mass=Read(record,"MASS");
    const float energy=Read(record,"ENERGY");
    const float cost=Read(record,"COST");
    ++def->mLevel;
    mArmy->SetResearchFlag(mTech,2,false,boost);
    mArmy->SetResearchFlag(mTech,1,true,boost);
    if (!workInProgress) {
        // The game feeds MASS to slot zero, ENERGY to slot one, then COST
        // to slot two in three independent, balance-limited calls.
        if (!economy && (mass>0 || energy>0 || cost>0))
            throw std::logic_error("research payment needs an economy");
        if (mass>0) economy->Take({mass,0,0});
        if (energy>0) economy->Take({0,energy,0});
        if (cost>0) economy->Take({0,0,cost});
        if (!SIM_EnableQuickResearch(*mSim)) mDuration=Delay(seconds);
    }
    if (auto* stats=mArmy->GetStats()) {
        stats->Add("Economy_Research_Learned_Count",1);
        auto removal=LuaRawField(mData,"BuildRestrictionRemoval");
        if (removal.State() && !LuaIsNil(removal)) stats->Add("Economy_Research_Units_Unlocked",1);
    }
    ++mState;
}

CResearchScriptTask::~CResearchScriptTask() { Unsubscribe(); }

LuaObject CResearchScriptTask::Metatable(lua_State* state) {
    static LuaMetatableFactory factory;                                        // 0x1577dfc
    return factory.Get(state);
}

ResearchDef* CResearchScriptTask::Definition() {
    if (!mDefinition) mDefinition=mArmy->FindResearch(mTech);
    return mDefinition;
}

int CResearchScriptTask::Execute() {
    if (!mState) return 1;
    if (mState==1) {
        mState=2;
        const int duration=mDuration;
        if (auto* brain=mArmy->GetBrain()) {
            ScopedWeakPtr<CScriptObject> alive(this);
            CallEntityMethod(*brain,"OnResearchTechnology",mName.c_str(),"started");
            if (!alive.Get()) return 1;
        }
        return duration;
    }
    if (mState!=2) return kTaskDone;
    unsigned boost=mCommand->mConstant.mWord8;
    mArmy->SetResearchFlag(mTech,2,true,boost);
    mArmy->SetResearchFlag(mTech,1,false,boost);
    auto* def=Definition();
    if (def && !def->mModifiers.empty()) {
        // A Lua handler can clear the queue and destroy this task.
        ScopedWeakPtr<CScriptObject> alive(this);
        const auto name=mName;
        for (auto& [modifier,category]:def->mModifiers) {
            mArmy->ApplyResearch(name,category,def->mLevel,modifier);
            if (!alive.Get()) return 1;
        }
        if (auto* brain=mArmy->GetBrain()) {
            CallEntityMethod(*brain,"OnResearchTechnology",name.c_str(),"complete");
            if (!alive.Get()) return 1;
            brain=mArmy->GetBrain();
            if (brain && brain->mCommandSpending) brain->mCommandSpending->RecordResearch(name);
            if (!alive.Get()) return 1;
        }
    }
    ++mState;
    return 1;
}

void CResearchScriptTask::OnEvent(EResearchCommandEvent) {
    mState=0;
    Wake(0,false);
}
} // namespace Moho
