#include "AiBrainLuaInternal.h"
#include "AiReconDB.h"
#include "BuildOccupancy.h"
#include "CategoryLua.h"
#include "DrawBounds.h"
#include "DrawMath.h"
#include "LuaDiagnostic.h"
#include "LuaTableInsert.h"
#include "LuaVectors.h"
#include "Unit.h"
#include "EntityBlueprint.h"

namespace Moho {
EAlliance IArmy::AllianceTo(const IArmy* other) const {
    if (!other) return ALLIANCE_Neutral;
    auto index=other->mConstant.mIndex;
    if (index==mConstant.mIndex) return ALLIANCE_Ally;
    for (int i=0;i<3;++i) if (mVariable.mSets[i].Contains(index)) return EAlliance(i);
    return ALLIANCE_Neutral;
}

namespace {
constexpr EAlliance any=EAlliance(3);

template<class Filter,class Accept>
void VisitUnits(const CAiBrain& brain,const EntityCategory& category,
                const BuildOccupancy::Hits& hits,Filter filter,Accept accept) {
    auto* army=brain.mArmy;
    auto* recon=army->GetRecon();
    for (const auto& hit:hits) {
        auto* entity=hit.entity;
        if (!entity) continue;
        auto* unit=entity->AsUnit();
        if (!unit) continue;
        if (unit->IsDead() && !unit->HasState(51)) continue;                   // 0x794730
        if (unit->IsDestroyed() || !filter(*unit)) continue;
        if (unit->mArmy!=army && (!recon || !recon->FindBlip(unit))) continue;
        auto* bp=unit->mConstant.mBlueprint;
        if (bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) accept(unit);
    }
}
template<class Filter,class Accept>
void Around(const CAiBrain& brain,const EntityCategory& category,const gpg::Vector3& position,
            float radius,Filter filter,Accept accept) {
    if (!brain.mArmy || !brain.mSim || !brain.mSim->mOccupancy) return;
    gpg::fastvector_n<SpatialHit,20> hits;
    brain.mSim->mOccupancy->QueryRadius(position,radius,0x100,hits);
    VisitUnits(brain,category,hits,filter,accept);
}
} // namespace

int CAiBrain::CountEnemyUnitsAlongLine(const EntityCategory& category,const gpg::Vector3& from,
                                      const gpg::Vector3& to) const {
    if (!mArmy || !mSim || !mSim->mOccupancy) return 0;
    auto direction=to-from;
    float length=float(draw::Sqrt(direction.z*direction.z+direction.y*direction.y+direction.x*direction.x));
    draw::Normalize(direction);
    // Preserve the sloped forward axis. The cross product with up is not normalized.
    auto side=gpg::Vector3{direction.y*0.f-direction.z,direction.z*0.f-direction.x*0.f,
                           direction.x-direction.y*0.f};
    draw::Box3f box{(to+from)*.5f,{direction,{0,1,0},side},{length*.5f+55.f,1000.f,27.5f}};
    gpg::fastvector_n<SpatialHit,50> hits;
    mSim->mOccupancy->QueryOrientedBox(box,0x100,hits);
    int count=0;
    VisitUnits(*this,category,hits,[&](const Unit& u) {
        return !(u.mVariable.mUnknown64<1.f) && mArmy->AllianceTo(u.mArmy)==ALLIANCE_Enemy;
    },[&](Unit*) { ++count; });
    return count;
}

CommandUnits CAiBrain::GetUnitsAroundPoint(const EntityCategory& category,
        const gpg::Vector3& position,float radius,EAlliance alliance) const {
    CommandUnits result;
    Around(*this,category,position,radius,
        [&](const Unit& u) { return alliance==any || mArmy->AllianceTo(u.mArmy)==alliance; },
        [&](Unit* u) { result.Insert(u); });
    return result;
}

CommandUnits CAiBrain::GetArmyUnitsAroundPoint(const EntityCategory& category,
        const gpg::Vector3& position,float radius,unsigned armyIndex) const {
    CommandUnits result;
    Around(*this,category,position,radius,
        [&](const Unit& u) { return u.mArmy && u.mArmy->mConstant.mIndex==armyIndex; },
        [&](Unit* u) { result.Insert(u); });
    return result;
}

int CAiBrain::GetNumUnitsAroundPoint(const EntityCategory& category,
        const gpg::Vector3& position,float radius,EAlliance alliance) const {
    int count=0;
    Around(*this,category,position,radius,
        [&](const Unit& u) { return alliance==any || mArmy->AllianceTo(u.mArmy)==alliance; },
        [&](Unit*) { ++count; });
    return count;
}

int CAiBrain::CountAllianceUnits(const EntityCategory& category,const gpg::Vector3& position,
        float radius,bool completeOnly,EAlliance alliance) const {
    int count=0;
    Around(*this,category,position,radius,
        [&](const Unit& u) {
            if (completeOnly && u.mVariable.mUnknown64<1) return false;
            // 0x62d4a0 always compares the requested alliance, even for 3.
            return mArmy->AllianceTo(u.mArmy)==alliance;
        },
        [&](Unit*) { ++count; });
    return count;
}

namespace ai_lua {
namespace {
template<bool list>
int Nearby(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    const auto& category=AsEntityCategory(LuaObject(L,2));
    auto position=SCR_ReadVector3(LuaObject(L,3));
    float radius=LuaArgument(L,4).ToNumber();
    EAlliance alliance=any;
    if (lua_gettop(L)==5) LuaSetEnum(L,gpg::REF_MakeDynamic(&alliance),String(L,5));
    if constexpr (list) {
        auto entries=brain.GetUnitsAroundPoint(category,position,radius,alliance).mMembers;
        lua_createtable(L,int(entries.size()),0);
        for (auto* entity:entries) LuaTableInsert(L,static_cast<Unit*>(entity)->GetLuaObject());
    } else {
        lua_pushnumber(L,float(brain.GetNumUnitsAroundPoint(category,position,radius,alliance)));
    }
    return 1;
}
} // namespace

const LuaBinding areaQueries[]{
    {"GetNumUnitsAroundPoint","CAiBrain:GetNumUnitsAroundPoint()",Method<Nearby<false>>},
    {"GetUnitsAroundPoint","CAiBrain:GetUnitsAroundPoint()",Method<Nearby<true>>}
};
} // namespace ai_lua
} // namespace Moho
