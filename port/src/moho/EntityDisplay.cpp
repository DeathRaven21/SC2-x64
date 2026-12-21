#include "EntityDisplay.h"
#include "BatchCache.h"
#include "MeshBlueprint.h"
#include "Path.h"
#include "ResourceId.h"
#include "ResourceManager.h"
#include "ReconBlip.h"
#include "Shield.h"
#include "SimArmy.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
bool Local(const Entity& e) {
    const auto& sim=*e.mSim;
    return (sim.mFocusArmy==~0u && sim.mPreviousFocusArmy==~0u) ||
           (e.mArmy && e.mArmy->mConstant.mIndex==sim.mFocusArmy);
}
void BaseVisibility(Entity& e) {                                              // 0x75e620
    auto& v=e.mVariable;
    if (!e.mArmy) {
        v.mVisibility=EVisibilityMode(e.mUnknown244);
        v.mUnknown118=true;
        return;
    }
    if (Local(e)) v.mVisibility=EVisibilityMode(e.mUnknown238);
    else {
        const auto& sim=*e.mSim;
        unsigned index=sim.mPreviousFocusArmy;
        auto* viewer=index<sim.mArmies.size() ? sim.mArmies[index] : nullptr;
        // The source army tests its own relation to the previous viewer.
        switch (e.mArmy->AllianceTo(viewer)) {
        case ALLIANCE_Neutral: v.mVisibility=EVisibilityMode(e.mUnknown244);break;
        case ALLIANCE_Ally: v.mVisibility=EVisibilityMode(e.mUnknown23C);break;
        case ALLIANCE_Enemy: v.mVisibility=EVisibilityMode(e.mUnknown240);break;
        }
    }
    v.mUnknown118=v.mVisibility!=VIZMODE_Never;
}
bool ShieldVisible(const Shield& s) {                                         // 0x8a9310
    if (Local(s)) return true;
    auto* owner=s.mOwner.Get();
    auto* u=owner ? owner->AsUnit():nullptr;
    if (!u) return true;
    if (!u->mLifecycle) return false;
    const auto& list=u->mLifecycle->mReconBlips;
    return !list.empty() && list[0] && list[0]->mVariable.mUnknown118;
}
void Change(Entity& e,int& field,EVisibilityMode value) {
    field=value;
    RefreshEntityVisibility(e);
    if (e.mDirty.Empty()) e.mDirty.MoveToTailOf(&e.mSim->mDirty);
}
} // namespace

void RefreshEntityVisibility(Entity& e) {
    BaseVisibility(e);
    if (auto* unit=e.AsUnit()) {                                              // 0x79f3b0
        auto* bp=unit->GetUnitBlueprint();
        e.mVariable.mUnknown118=Local(e) || (bp && bp->mGeneral.mEnvironmental);
    } else if (auto* blip=e.AsBlip()) {                                       // 0x67b7c0
        const auto& sim=*e.mSim;
        unsigned viewer=sim.mFocusArmy==~0u ? sim.mPreviousFocusArmy : sim.mFocusArmy;
        e.mVariable.mUnknown118=viewer<blip->mPerArmy.size() && blip->mPerArmy[viewer].mVisible;
    } else if (auto* shield=dynamic_cast<Shield*>(&e)) e.mVariable.mUnknown118=ShieldVisible(*shield);
}

void SetOwnerVisibility(Entity& e,EVisibilityMode v) { Change(e,e.mUnknown238,v); }
void SetEnemyVisibility(Entity& e,EVisibilityMode v) { Change(e,e.mUnknown240,v); }
void SetAllyVisibility(Entity& e,EVisibilityMode v) { Change(e,e.mUnknown23C,v); }
void SetNeutralVisibility(Entity& e,EVisibilityMode v) { Change(e,e.mUnknown244,v); }

bool SetEntityTextureSet(Entity& e,const std::string& name) {
    const auto* mesh=e.mVariable.mMesh;
    if (!mesh || mesh->mLODs.empty()) return false;
    const auto& sets=mesh->mLODs.front().mMaterialSets;
    for (unsigned i=0;i<sets.size();++i) {
        if (gpg::STR_ToLower(sets[i].mName.c_str())!=gpg::STR_ToLower(name.c_str())) continue;
        e.mVariable.mUnknown110=int(i);
        return true;
    }
    return false;
}

void SetEntityStrategicUnderlay(Entity& e,const RResId& id,ResourceFactoryHost* resources) {
    auto& icon=e.mVariable.mStrategicIcon;
    // Clearing an override releases the local copy without queueing the entity.
    if (id.mName.empty()) {
        icon.reset();
        return;
    }
    if (PATH_IsAbsolute(id.mName.c_str())) return;
    std::string path="/textures/ui/common/game/strategicicons/";
    path+=id.mName.c_str();
    path+="_rest.dds";
    auto& host=resources ? *resources:ResourceManager::Get();
    icon=BatchTextureCache::Get().File(host,path.c_str(),0);
    // Even a missing texture moves the entity to the end of the dirty list.
    if (e.mSim) e.mDirty.MoveToTailOf(&e.mSim->mDirty);
}
} // namespace Moho
