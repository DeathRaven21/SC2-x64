#include "Platoon.h"
#include "PlatoonTask.h"
#include "AiSkirmishItem.h"
#include "EntityScript.h"
#include "LuaFactory.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject Prototype(lua_State* state) {                                       // 0x8414b0
    if (!state) return {};
    auto imported=LuaImport(state,"/lua/ai/platoon.lua");
    if (!imported.Push()) return {};
    LuaObject module(state,-1);
    lua_pop(state,1);
    if (LuaIsNil(module)) return {};
    auto prototype=LuaRawField(module,"Platoon");
    if (!LuaIsNil(prototype)) return prototype;
    gpg::LOG_Printf(" can't find Platoon, using CPlatoon directly");
    return PlatoonMethods().Get(state);                                       // 0x84a140
}
} // namespace

LuaMetatableFactory& PlatoonMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::Platoon};
    return factory;
}

CPlatoon::CPlatoon(Sim& sim,SimArmy& army,const char* pattern,const char* ai)
    : CPlatoon(Prototype(sim.mLua)) {
    mSim=&sim;
    mArmy=&army;
    if (pattern) mTemplateName=pattern;
    if (ai) mAI=ai;
    mController=std::make_unique<RootPlatoonTask>(*this,army.mPlanFactory);
    CallEntityMethod(*this,"OnCreate",mAI.c_str());
}

void CPlatoon::SetAI(const char* ai) {
    std::string next=ai ? ai:"";
    if (next==mAI) return;
    ScopedWeakPtr<CScriptObject> alive(this);
    CallEntityMethod(*this,"OnDestroy");
    if (!alive.Get()) return;
    mAI=next;
    CallEntityMethod(*this,"OnCreate",next.c_str());
}
void CPlatoon::Select(const char* id,int limit,UnitSet& out) const {
    if (auto* squad=GetSquad(SQUADCLASS_Unassigned)) squad->Select(id,limit,out);
}
void CPlatoon::SetSkirmishBase(AiSkirmishBase* base) {
    mSkirmishBase=base;
    mFlag12C=true;
    if (mItem) mItem->AddInstance();
}
void CPlatoon::ReleaseInstance() {
    if (mFlag12C && mItem) mItem->RemoveInstance();
}
void CPlatoon::OnDestroy() {
    ScopedWeakPtr<CScriptObject> alive(this);
    CallEntityMethod(*this,"OnDestroy");
    if (alive.Get() && mSkirmishBase) ReleaseInstance();
}

CPlatoon* SimArmy::MakePlatoon(const char* pattern,const char* ai) {
    auto* sim=GetSim();
    if (!sim) throw std::logic_error("army has no simulation");
    auto value=std::make_unique<CPlatoon>(*sim,*this,pattern,ai);
    auto* raw=value.get();
    mPlatoonOwners.push_back(std::move(value));
    try { mPlatoons.push_back(raw); }
    catch (...) {
        mPlatoonOwners.pop_back();
        throw;
    }
    return raw;
}
void SimArmy::Disband(CPlatoon& target) {
    auto* pool=FindPlatoon("ArmyPool");
    if (&target!=pool) RemovePlatoon(target,pool);
}
void SimArmy::Disband(const char* name) {
    auto* pool=FindPlatoon("ArmyPool");
    if (auto* target=FindPlatoon(name)) RemovePlatoon(*target,pool);
}
bool CSquad::Idle() const {
    for (auto* p:mMembers) {
        auto* unit=static_cast<Unit*>(p);
        if (unit && !unit->IsDead() && !unit->IsIdle()) return false;
    }
    return true;
}

bool CPlatoon::Idle() const {
    // Only the first squad for each numbered class is inspected. Orders
    // of unassigned units have no effect on this particular test.
    for (int i=1;i<=5;++i)
        if (auto* squad=GetSquad(ESquadClass(i));squad && !squad->Idle()) return false;
    return true;
}

void SimArmy::CullPlatoons() {
    gpg::fastvector_n<CPlatoon*,8> retired;
    auto it=mPlatoons.begin();
    while (it!=mPlatoons.end()) {
        auto* platoon=*it;
        bool retire=platoon->mFlag12D && platoon->Idle();
        if (retire) {
            auto* pool=FindPlatoon("ArmyPool");
            if (pool && pool!=platoon) platoon->TransferTo(*pool);
        }
        if (!retire && !platoon->mUniqueName.c_str()[0]) {
            unsigned units=0;
            for (auto* squad:platoon->mSquads) units+=unsigned(squad->Size());
            retire=!units;
        }
        if (retire) {
            retired.InsertRange(retired.end(),&platoon,&platoon+1);
            it=mPlatoons.erase(it);
        } else ++it;
    }
    // Every retired platoon leaves the public list before OnDestroy runs.
    for (auto* platoon:retired) {
        platoon->mFlag131=true;
        DestroyPlatoon(*platoon);
    }
}

void SimArmy::RemovePlatoon(CPlatoon& target,CPlatoon* pool) {
    auto it=std::find(mPlatoons.begin(),mPlatoons.end(),&target);
    if (it==mPlatoons.end()) return;
    if (pool && &target!=pool) target.TransferTo(*pool);
    mPlatoons.erase(it);
    DestroyPlatoon(target);
}
void SimArmy::DestroyPlatoon(CPlatoon& target) {
    // Hold the removed object locally. OnDestroy can re-enter the army
    // and change either list. Explicitly borrowed entries stay external.
    std::unique_ptr<CPlatoon> removed;
    auto owned=std::find_if(mPlatoonOwners.begin(),mPlatoonOwners.end(),
        [&](const auto& p) { return p.get()==&target; });
    if (owned!=mPlatoonOwners.end()) {
        removed=std::move(*owned);
        mPlatoonOwners.erase(owned);
    }
    target.OnDestroy();
    // When the pool is absent or has no unassigned squad the x86 code
    // can leave stale pointers at Unit+0x888 after deleting the platoon.
    if (removed) {
        for (auto* squad:removed->mSquads)
            for (auto* member:squad->mMembers)
                if (auto* unit=static_cast<Unit*>(member);unit && unit->mPlatoon==removed.get())
                    unit->mPlatoon=nullptr;
    }
}
} // namespace Moho
