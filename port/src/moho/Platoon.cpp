#include "Platoon.h"
#include "PlatoonOrders.h"
#include "PlatoonTask.h"
#include "AiAttacker.h"
#include "CommandQueue.h"
#include "UnitEnums.h"
#include "EntityDB.h"
#include "InstanceCounter.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter counter{"class Moho::CPlatoon"};

template<bool minimum> float Range(const CSquad& squad) {
    float range=minimum ? -1.f:0.f;
    for (auto* member:squad.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        // Both versions raise the running result to the next unit's
        // guard radius before comparing the ranges of its enabled weapons.
        auto guard=unit->GetUnitBlueprint()->mAI.mGuardScanRadius;
        if (guard>range) range=guard;
        for (unsigned j=0;unit->mAttacker && j<unit->mAttacker->WeaponCount();++j) {
            if (!unit->mAttacker->WeaponAt(j)->mEnabled) continue;
            auto value=unit->mAttacker->WeaponAt(j)->mAttributes.mMaxRadius;
            if constexpr (minimum) {
                if (value>0 && (range<0 || range>value)) range=value;
            } else if (value>range) range=value;
        }
    }
    return range;
}

bool Matches(const RUnitBlueprint& bp,const char* name) {
    return !_stricmp(bp.mBlueprintId.c_str(),name);
}
bool Matches(const RUnitBlueprint& bp,const EntityCategory& category) {
    return category.mSet.Contains(unsigned(bp.mBlueprintOrdinal));
}
template<class Filter>
int SelectUnits(const CSquad& squad,const Filter& filter,int limit=0,UnitSet* output=nullptr) {
    int count=0;
    for (auto* entity:squad.mMembers) {
        auto* u=static_cast<Unit*>(entity);
        if (!u || u->IsDead() || u->IsDestroyed() || u->IsBeingBuilt()) continue;
        if (!Matches(*u->GetUnitBlueprint(),filter)) continue;
        ++count;
        if (output) {
            output->Insert(u);
            // The first match is inserted even for a nonpositive limit.
            if (count>=limit) break;
        }
    }
    return count;
}
} // namespace

CSquad::CSquad(Sim& sim,ESquadClass kind,const char* formation)
    : mClass(kind),mFormationName(formation ? formation:""),mSim(&sim) {
    if (!sim.mEntities) throw std::logic_error("squad has no simulation entity database");
    Link().MoveToTailOf(&sim.mEntities->mEntitySets);
}

gpg::Vector3 CSquad::Position() const {
    gpg::Vector3 out{};
    if (!Size()) return out;
    for (auto* e:mMembers) {
        const auto& p=static_cast<Unit*>(e)->GetPosition();
        out.x+=p.x;
        out.y+=p.y;
        out.z+=p.z;
    }
    float scale=1.f/float(Size());
    return {out.x*scale,out.y*scale,out.z*scale};
}

float CSquad::MinGuardScanRadius() const {
    float result=10000.f;
    for (auto* e:mMembers) {
        auto radius=static_cast<Unit*>(e)->GetUnitBlueprint()->mAI.mGuardScanRadius;
        if (radius<result) result=radius;
    }
    return result;
}
float CSquad::MaxRange() const { return Range<false>(*this); }
float CSquad::MinRange() const { return Range<true>(*this); }

bool CSquad::Contains(Unit& unit) const {
    return std::find(mMembers.begin(),mMembers.end(),&unit)!=mMembers.end();
}
void CSquad::Remove(Unit& unit) {
    unit.mPlatoon=nullptr;
    auto** at=std::find(mMembers.begin(),mMembers.end(),&unit);
    if (at!=mMembers.end()) mMembers.EraseRange(at,at+1);
}
void CSquad::Remove(const UnitSet& set) {
    for (auto* e:set.mMembers) Remove(*static_cast<Unit*>(e));
}
void CSquad::Add(CPlatoon& owner,const UnitSet& set) {
    for (auto* e:set.mMembers) static_cast<Unit*>(e)->mPlatoon=&owner;
    for (auto* e:set.mMembers) Insert(static_cast<Unit*>(e));
    owner.mFlag12E=false;
}
bool CSquad::HasUnitState(int state) const {
    for (auto* member:mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (unit && !unit->IsDead() && unit->HasState(state)) return true;
    }
    return false;
}

int CSquad::Count(const char* name) const { return SelectUnits(*this,name); }
int CSquad::Count(const EntityCategory& category) const { return SelectUnits(*this,category); }
void CSquad::Select(const char* name,int limit,UnitSet& out) const {
    SelectUnits(*this,name,limit,&out);
}
void CSquad::Select(const EntityCategory& category,int limit,UnitSet& out) const {
    SelectUnits(*this,category,limit,&out);
}

CPlatoon::CPlatoon() { counter.Update(1); }
CPlatoon::CPlatoon(const LuaObject& prototype) : CScriptObject(prototype) { counter.Update(1); }
CPlatoon::~CPlatoon() {
    for (auto* squad:mSquads) delete squad;
    mSquads.ResetStorage();
    mController.reset();
    counter.Update(-1);
}
int CPlatoon::InstanceCount() { return counter.Update(0); }

void CPlatoon::SetTaskType(ESkirmishPlatoonTaskType type) {
    if (!mController) throw std::logic_error("platoon has no root task");
    mController->Select(type);
}
ESkirmishPlatoonTaskType CPlatoon::TaskType() const {
    return mController ? mController->mType:NoPlatoonTask;
}
bool CPlatoon::Contains(Unit& unit) const {
    for (auto* squad:mSquads) if (squad->Contains(unit)) return true;
    return false;
}
ESquadClass CPlatoon::SquadOf(Unit& unit) const {
    for (auto* squad:mSquads)
        if (squad->Contains(unit)) return squad->mClass;
    return SQUADCLASS_Unassigned;
}
UnitSet CPlatoon::Units() const {
    UnitSet all;
    for (auto* squad:mSquads) {
        if (!squad || !squad->Size()) continue;
        auto snapshot=squad->Units();
        for (auto* e:snapshot.mMembers) all.Insert(static_cast<Unit*>(e));     // 0x8060a0
    }
    return all;
}

UnitSet CPlatoon::GetFerryBeacons() const {
    UnitSet beacons;
    auto members=Units();
    for (auto* member:members.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit->HasState(UNITSTATE_Ferrying) || !unit->mCommandQueue) continue;
        auto* command=unit->mCommandQueue->Front();
        if (command)
            if (auto* beacon=command->mUnit.Get()) beacons.Insert(beacon);
    }
    return beacons;
}

void CPlatoon::Assign(const UnitSet& units,ESquadClass kind) {
    if (!mArmy) throw std::logic_error("platoon has no army");
    mArmy->RemoveFromPlatoon(units);
    auto* squad=GetSquad(kind);
    if (!squad) squad=&AddSquad(kind,"None");
    squad->Add(*this,units);
    mFlag12E=false;
}
void CPlatoon::Assign(Unit& unit,ESquadClass kind) {
    UnitSet one;
    one.Insert(&unit);
    Assign(one,kind);
}
void CPlatoon::Remove(Unit& unit) {
    mFlag12E=false;
    for (auto* squad:mSquads) {
        if (squad->Contains(unit)) {
            squad->Remove(unit);
            return;
        }
    }
}
void CPlatoon::TransferTo(CPlatoon& pool) {
    mFlag12E=false;
    auto* target=pool.GetSquad(SQUADCLASS_Unassigned);
    if (!target || &pool==this) return;
    pool.mFlag12E=false;
    for (auto*& squad:mSquads) {
        auto members=squad->Units();
        squad->Remove(members);
        delete squad;
        squad=nullptr;
        target->Add(pool,members);
    }
    mSquads.ResetStorage();
}
void CPlatoon::Reset104() {
    mValue104=mValue108=0;
    mValue10C=mValue110=0;
}
CSquad& CPlatoon::AddSquad(ESquadClass kind,const char* formation) {
    mFlag12E=false;
    if (!mSim) throw std::logic_error("platoon has no simulation");
    auto ptr=std::make_unique<CSquad>(*mSim,kind,formation);
    auto* squad=ptr.get();
    mSquads.InsertRange(mSquads.end(),&squad,&squad+1);
    return *ptr.release();
}
CSquad* CPlatoon::GetSquad(ESquadClass kind) const {
    for (auto* squad:mSquads) if (squad && squad->mClass==kind) return squad;
    return nullptr;
}

int CPlatoon::Count(const char* id) const {
    auto* pool=GetSquad(SQUADCLASS_Unassigned);
    return pool ? pool->Count(id):0;
}
int CPlatoon::Count(const EntityCategory& category) const {
    auto* pool=GetSquad(SQUADCLASS_Unassigned);
    return pool ? pool->Count(category):0;
}
bool CPlatoon::HasUnitState(ESquadClass kind,int state) const {
    for (int i=1;i<=5;++i) {
        if (kind!=AllAssignedSquads && kind!=i) continue;
        // 0x842550 receives the original class in ESI. The all-squads
        // path repeats that same lookup, even as the counter advances.
        auto* squad=GetSquad(kind);
        if (squad && squad->HasUnitState(state)) return true;
    }
    return false;
}

std::vector<CPlatoon*> SimArmy::GetPlatoons() const { return mPlatoons; }
CPlatoon* SimArmy::FindPlatoon(const char* name) const {
    for (auto* p:mPlatoons)
        if (p && !_stricmp(p->mUniqueName.c_str(),name)) return p;
    return nullptr;
}
CPlatoon* SimArmy::FindPlatoon(Unit& unit,ESquadClass& squad) const {
    for (auto* p:mPlatoons) {
        if (p && p->Contains(unit)) {
            squad=p->SquadOf(unit);
            return p;
        }
    }
    return nullptr;
}
void SimArmy::AssignToPlatoon(const UnitSet& units,const char* name) {
    RemoveFromPlatoon(units);
    if (auto* p=FindPlatoon(name)) p->Assign(units,SQUADCLASS_Unassigned);
}
void SimArmy::RemoveFromPlatoon(Unit& unit) {
    if (unit.mPlatoon) {
        unit.mPlatoon->Remove(unit);
        unit.mPlatoon=nullptr;
    }
}
void SimArmy::RemoveFromPlatoon(const UnitSet& units) {
    for (auto* e:units.mMembers)
        if (e) RemoveFromPlatoon(*static_cast<Unit*>(e));
}
int SimArmy::CountPlatoonsWithTemplate(const char* name) const {
    int count=0;
    for (auto* p:mPlatoons)
        if (p && !_stricmp(p->mTemplateName.c_str(),name)) ++count;
    return count;
}
int SimArmy::CountPlatoonsWithAI(const char* name) const {
    int count=0;
    for (auto* p:mPlatoons)
        if (p && !_stricmp(p->mAI.c_str(),name)) ++count;
    return count;
}
} // namespace Moho
