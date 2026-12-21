#include "InfluenceMap.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "ReconBlip.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho {
namespace {
using Short=std::int16_t;

Short Scaled(int value,int sign,float scale) {
    float amount=float(int(unsigned(value)*unsigned(sign)))*scale;
    return amount>=-0x1p31f && amount<0x1p31f ? Short(int(amount)):Short(0);
}

void Observe(SThreat& scores,const InfluenceMapEntry& entry,int sign) {
    auto& v=scores.mValues;
    const auto& bp=*entry.mBlueprint;
    bool mobile=bp.Query10();
    if (!entry.mIdentified) {
        // Radar-only contacts use fixed estimates until identified.
        v[0]+=mobile ? sign:5*sign;
        v[mobile ? (bp.mAir.mCanFly ? 4:3):1]+=mobile ? sign:5*sign;
        v[5]+=mobile ? sign:3*sign;
        v[6]+=mobile ? sign:3*sign;
        if (!mobile) v[9]+=4*sign;
        return;
    }
    const auto& d=bp.mDefense;
    Short air=Scaled(d.mAirThreatLevel,sign,entry.mScale);
    Short surface=Scaled(d.mSurfaceThreatLevel,sign,entry.mScale);
    Short economy=Scaled(d.mEconomyThreatLevel,sign,entry.mScale);
    Short total=Short(air+surface+economy);
    v[0]+=total;
    if (!mobile) {
        v[1]+=total;
        v[7]+=air;
        v[8]+=surface;
    } else if (bp.mAir.mCanFly) {
        v[4]+=total;
    } else if (entry.mLayer==LAYER_Land) {
        v[3]+=total;
    } else if (entry.mLayer==LAYER_Water) {
        auto mode=bp.mPhysics.mMotionType;
        if (mode==RULEUMT_AmphibiousFloating || mode==RULEUMT_Hover || mode==RULEUMT_Amphibious)
            v[3]+=total;
        else v[2]+=total;
    } else if (entry.mLayer==LAYER_Seabed || entry.mLayer==LAYER_Sub) {
        v[2]+=total;
    }
    v[5]+=air;
    v[6]+=surface;
    v[9]+=economy;
}

void UpdateContact(const SimArmy& viewer,InfluenceMapEntry& entry,Entity* entity,
                   InfluenceGrid& grid,const EntityCategory& extractors) {
    auto* owner=entry.mArmy;
    if (!owner) { entry.mScale=0;return; }
    bool ally=viewer.AllianceTo(owner)==ALLIANCE_Ally;
    if (ally) {
        entry.mIdentified=true;
        entry.mScale=entity && !entity->mVariable.mUnknown115 ? 1.f:0.f;
    } else if (owner->mVariable.mUnknown160) {
        entry.mScale=0;
    } else {
        entry.mTicks=entry.mTicks>0 ? entry.mTicks-1:0;
        if (!entry.mTicks) {
            float next=entry.mScale+.01f;
            if (next>-1.f) next=-1.f;
            if (entry.mScale-.01f>next) next=entry.mScale-.01f;
            entry.mScale=next;
        }
    }
    if (!(entry.mScale>0.f)) return;
    if (entity) entry.mLayer=entity->mVariable.mLayer;
    unsigned index=owner->mConstant.mIndex;
    if (index>=grid.mObserved.size() || !entry.mBlueprint) return;
    if (auto* blip=entity ? entity->AsBlip():nullptr) {
        auto viewerIndex=viewer.mConstant.mIndex;
        if (blip->Flag2(viewerIndex) || blip->Flag4(viewerIndex)) {
            entry.mIdentified=true;
        } else {
            // 0x67a520 is true for ordinary ReconBlips. The Unit override
            // tests for motion before the fallback category check.
            auto* unit=entity->AsUnit();
            auto* bp=entity->mConstant.mBlueprint;
            if (unit && !unit->HasUnitMotion() && bp && extractors.mSet.Contains(unsigned(bp->mBlueprintOrdinal)))
                entry.mIdentified=true;
        }
    }
    Observe(grid.mObserved[index],entry,ally ? -1:1);
}
} // namespace

void CInfluenceMap::Insert(EntId id,const gpg::Vector3& position,RUnitBlueprint& bp) {
    auto* sim=mArmy ? mArmy->GetSim():nullptr;
    if (!sim || !sim->mRules || mCells.empty()) return;
    const auto& commanders=sim->mRules->LookupCategory("COMMAND");
    if (bp.mGeneral.mCapCost<=0 && !commanders.mSet.Contains(unsigned(bp.mBlueprintOrdinal))) return;
    Remove(id);
    int cell=Index(position);
    unsigned army=(id.value>>20)&255;
    auto* owner=army!=255 && army<sim->mArmies.size() ? sim->mArmies[army]:nullptr;
    mCells[cell].mEntries[id.value]={id,owner,position,&bp};
    mLocations[id.value]=cell;
}

void CInfluenceMap::Remove(EntId id) {
    auto found=mLocations.find(id.value);
    if (found==mLocations.end()) return;
    auto cell=unsigned(found->second);
    if (cell<mCells.size()) mCells[cell].mEntries.erase(id.value);
    mLocations.erase(found);
}

void CInfluenceMap::Refresh(EntId id,const gpg::Vector3& position,RUnitBlueprint& bp) {
    auto found=mLocations.find(id.value);
    if (found!=mLocations.end()) {
        int cell=found->second;
        if (cell==Index(position) && unsigned(cell)<mCells.size()) {
            auto& entries=mCells[cell].mEntries;
            if (auto it=entries.find(id.value);it!=entries.end()) {
                auto& entry=it->second;
                entry.mScale=1.f;
                entry.mTicks=2;
                entry.mPosition=position;
            }
            return;
        }
        Remove(id);
    }
    Insert(id,position,bp);
}

void CInfluenceMap::Update() {
    auto* sim=mArmy ? mArmy->GetSim():nullptr;
    if (!sim || !sim->mRules) return;
    auto& extractors=sim->mRules->LookupCategory("MASSEXTRACTION");
    for (auto& cell:mCells) {
        cell.Decay();
        std::fill(cell.mObserved.begin(),cell.mObserved.end(),SThreat{});
        for (auto it=cell.mEntries.begin();it!=cell.mEntries.end();) {
            auto& entry=it->second;
            auto* entity=sim->mEntities ? sim->mEntities->Find(entry.mId):nullptr;
            UpdateContact(*mArmy,entry,entity,cell,extractors);
            // 0x82ddf7 reads the old node after erasure. Snapshot the
            // scale while it still belongs to the tree.
            float scale=entry.mScale;
            if (!(scale>0.f)) {
                mLocations.erase(entry.mId.value);
                it=cell.mEntries.erase(it);
            } else ++it;
            sim->mSync.Update(&scale,sizeof scale);
        }
    }
    std::uint32_t digest[4];
    sim->mSync.Final(digest);
    SIM_Log(*sim,"after inf checksum=%s\n",gpg::MD5Context::Hex(digest).c_str());
}
} // namespace Moho
