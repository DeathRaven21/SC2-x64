#include "AiBrainLuaInternal.h"
#include "AiReconDB.h"
#include "CategoryLua.h"
#include "GameRules.h"
#include "LuaDiagnostic.h"
#include "LuaTableInsert.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
EntityCategory Structures(const CAiBrain& brain) {
    if (!brain.mSim || !brain.mSim->mRules) return {};
    auto& rules=*brain.mSim->mRules;
    const auto& mobile=rules.LookupCategory("MOBILE");
    return rules.LookupCategory("STRUCTURE")-mobile;
}
} // namespace

int SimArmy::CountUnitsInBox(const gpg::Vector3& low,const gpg::Vector3& high,
                             const CommandUnits& members) const {
    int n=0;
    for (auto* entity:members.mMembers) {
        if (!entity) continue;
        const auto& pos=static_cast<Unit*>(entity)->GetPosition();
        if (low.x>pos.x || pos.x>high.x || low.z>pos.z || pos.z>high.z) continue;
        ++n;
    }
    return n;
}

gpg::Vector3 CAiBrain::BasePosition() const {
    gpg::Vector3 sum{};
    if (!mArmy) return sum;
    auto structures=mArmy->CollectUnits(Structures(*this));
    int count=0;
    for (auto* entity:structures.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit || unit->IsDead() || unit->IsDestroyed()) continue;
        const auto& p=unit->GetPosition();
        sum.x+=p.x;
        sum.y+=p.y;
        sum.z+=p.z;
        ++count;
    }
    if (count) {
        const float scale=1.f/float(count);
        sum.x*=scale;
        sum.y*=scale;
        sum.z*=scale;
    }
    return sum;
}

SimArmy* CAiBrain::FindClosestArmyWithBase(EAlliance alliance) const {
    auto origin=BasePosition();
    auto* recon=mArmy ? mArmy->GetRecon():nullptr;
    if (!recon || !mSim || !mSim->mRules) return nullptr;
    float distance=std::numeric_limits<float>::infinity();                      // 0x106d4b0
    SimArmy* nearest=nullptr;
    for (auto* blip:recon->Blips()) {
        auto* unit=blip ? blip->mSource.Get():nullptr;
        if (!unit || unit->IsDead() || mArmy->AllianceTo(unit->mArmy)!=alliance) continue;
        const auto& structures=mSim->mRules->LookupCategory("STRUCTURE");
        auto* bp=unit->GetUnitBlueprint();
        if (!bp || !structures.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
        const auto& pos=unit->GetPosition();
        float x=origin.x-pos.x,y=origin.y-pos.y,z=origin.z-pos.z;
        float squared=z*z+y*y+x*x;
        if (squared<distance) {
            nearest=unit->mArmy;
            distance=squared;
        }
    }
    return nearest;
}

void CAiBrain::SetUpAttackVectorsToArmy(const EntityCategory* target) {
    if (target) mAttackCategory=*target;
    else mAttackCategory=Structures(*this);
    RebuildAttackVectors();
}

void CAiBrain::RebuildAttackVectors() {
    if (!mCurrentEnemy || !mSim || !mSim->mMap) return;
    int width=mSim->mMap->Width()>>5,height=mSim->mMap->Height()>>5;
    mAttackVectors.clear();
    auto members=mCurrentEnemy->CollectUnits(mAttackCategory);
    std::vector<std::vector<bool>> grid;
    for (int z=0;z<height;++z) {
        grid.emplace_back();
        for (int x=0;x<width;++x) {
            gpg::Vector3 low{float(x*32),0,float(z*32)};
            gpg::Vector3 high{low.x+32,0,low.z+32};
            grid.back().push_back(mCurrentEnemy->CountUnitsInBox(low,high,members)>0);
        }
    }
    // Emit every empty-cell to occupied-neighbor pair in row-major order.
    // Units exactly on a shared boundary can mark more than one cell.
    for (int z=0;z<height;++z) for (int x=0;x<width;++x) {
        if (grid[z][x]) continue;
        gpg::Vector3 position{float(x*32+16),0,float(z*32+16)};
        for (int row=std::max(0,z-1);row<=std::min(height-1,z+1);++row)
            for (int column=std::max(0,x-1);column<=std::min(width-1,x+1);++column) {
                if (!grid[row][column]) continue;
                gpg::Vector3 direction{float(column*32+16)-position.x,0,float(row*32+16)-position.z};
                mAttackVectors.push_back({position,direction});
            }
    }
}

namespace ai_lua {
namespace {
int FindClosestArmyWithBase(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {     // 0x6468f0
    EAlliance alliance{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&alliance),String(L,2));
    auto* army=brain.FindClosestArmyWithBase(alliance);
    Push(L,army ? army->GetBrain():nullptr);
    return 1;
}
int SetUpAttackVectorsToArmy(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {    // 0x646c00
    if (lua_isnoneornil(L,2)) brain.SetUpAttackVectorsToArmy(nullptr);
    else brain.SetUpAttackVectorsToArmy(&AsEntityCategory(LuaObject(L,2)));
    return 1; // Original returns the existing top stack value.
}
int GetAttackVectors(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x646e60
    auto vectors=brain.GetAttackVectors();
    if (vectors.empty()) lua_pushnil(L);
    else {
        lua_createtable(L,int(vectors.size()),0);
        for (const auto& v:vectors) LuaTableInsert(L,SCR_PointVectorObject(L,v));
    }
    return 1;
}
} // namespace

const LuaBinding attackQueries[]{
    {"FindClosestArmyWithBase","CAiBrain:FindClosestArmyWithBase()",Method<FindClosestArmyWithBase>},
    {"SetUpAttackVectorsToArmy","CAiBrain:SetUpAttackVectorsToArmy()",Method<SetUpAttackVectorsToArmy>},
    {"GetAttackVectors","CAiBrain:GetAttackVectors()",Method<GetAttackVectors>}
};
} // namespace ai_lua
} // namespace Moho
