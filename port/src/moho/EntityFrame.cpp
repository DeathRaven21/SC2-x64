#include "SimFrame.h"
#include "AiBuilder.h"
#include "AiAttacker.h"
#include "CommandCosts.h"
#include "EntityMesh.h"
#include "UnitLifecycle.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include "CommandQueue.h"
#include "Entity.h"
#include "EntityFrameVector.h"
#include "EntityDisplay.h"
#include "MatrixOps.h"
#include "Prop.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
EntId IdOf(Entity* value) {
    return value ? value->mConstant.mEntity : EntId{0xf0000000u};
}

void Reveal(SimFrame& frame,Entity& entity) {                                 // 0x760760
    const SSTIUnitConstantData* info=nullptr;
    if (auto* unit=entity.AsUnit()) info=&unit->mUnitConstant;                 // 0x79fd00
    else if (auto* blip=entity.AsBlip()) info=&blip->mUnitConstant;            // 0x67b830
    if (info) {
        auto& out=frame.mNewUnits.emplace_back();
        out.mEntity=entity.mConstant;
        out.mUnit=*info;
        for (auto& value:out.mUnit.mValues) value=gpg::LoadX87(value);
    } else {
        AppendFrameRecord(frame.mNewEntities,entity.mConstant);
    }
    entity.mUnknown1A3=true;
}

void Hide(SimFrame& frame,Entity& entity) {                                   // 0x7607c0
    AppendFrameRecord(frame.mHiddenEntities,entity.mConstant.mEntity);
    entity.mUnknown1A3=false;
}

void Update(SimFrame& frame,Entity& entity) {                                 // 0x7607f0
    auto& data=entity.mVariable;
    data.mUnknown68=IdOf(entity.mParent.Get());
    auto& children=entity.mAttachedEntities;
    data.mAttachments.resize(children.size(),SSTIEntityAttachInfo{});
    for (std::size_t i=0;i<children.size();++i)
        data.mAttachments[i].mEntity=IdOf(children[i].Get());
    auto& entry=AppendFrameRecord(frame.mUpdates.mEntities,STIEntityUpdate{EntId{0xf0000000u},{}});
    entry.mId=entity.mConstant.mEntity;
    entry.mData=data;
}

void PublishProp(SimFrame& frame,Prop& prop) {                              // 0x807550
    if (!prop.mUnknown1A2) {
        if (!prop.mUnknown1A3) Reveal(frame,prop);
        Update(frame,prop);
    } else if (prop.mUnknown1A3) {
        auto& ids=prop.mKilled?frame.mKilledProps:frame.mHiddenEntities;
        AppendFrameRecord(ids,prop.mConstant.mEntity);
        prop.mUnknown1A3=false;
    }
    // Moving props stay on the dirty list for the next interpolated pose.
    const auto& v=prop.mVariable;
    if (draw::Equal(v.mTransform28,v.mTransform44)) prop.mDirty.Unlink();
}

void SampleWeapons(Unit& unit) {
    auto& list=unit.mUnitVariable.mWeapons;
    auto* attacker=unit.mAttacker;
    unsigned count=attacker ? attacker->WeaponCount():0;
    // 0x79f746 only grows the array. A missing slot keeps its previous data.
    if (count>list.size()) list.resize(count);
    for (unsigned i=0;i<count;++i) {
        auto* weapon=attacker->WeaponAt(i);
        if (!weapon) continue;
        auto& info=list[i];
        info.mUnknown00=weapon->mTargetRestrictDisallow;                       // 0x794bb0
        info.mUnknown28=weapon->mTargetRestrictOnlyAllow;                      // 0x794be0
        info.mLayer=ELayer(weapon->mFlags7C);
        info.mUnknown120=weapon->mAttributes.mMinRadius;
        info.mUnknown124=weapon->mAttributes.mMaxRadius;
        info.mUnknown12C=weapon->mEnabled;
        auto* bp=weapon->mBlueprint;
        if (bp) {
            for (unsigned index:{4u,0u,1u,2u,3u})
                info.mTargetRestrictByLayer[index]=bp->mTargetRestrictByLayer.Get(ELayer(1u<<index));
        }
        info.mUnknown128=bp && bp->mEffectiveRadius>=0 ? gpg::LoadX87(bp->mEffectiveRadius)
                                                       : weapon->mAttributes.mMaxRadius;
    }
}

void SampleUnit(Unit& unit) {                                                 // 0x79f480
    auto& data=unit.mUnitVariable;
    if (unit.mUnknown9B2) {
        data.mUnknown00=IdOf(unit.mRelatedUnit.Get());
        data.mUnknownD4[0]=IdOf(unit.mBuildTarget.Get());
        data.mUnknownD4[1]=IdOf(unit.mGuardTarget.Get());
        data.mUnknownD4[2]=IdOf(unit.mAttackTarget.Get());
        auto* silo=unit.mSiloBuild;
        for (int i=0;i<3;++i) data.mUnknown3C[0][i]=silo ? silo->Queued(i):0;
        for (int i=0;i<3;++i) data.mUnknown3C[1][i]=silo ? silo->Ammo(i):0;
        for (int i=0;i<3;++i) data.mUnknown3C[2][i]=silo ? silo->Capacity(i):0;
        if (!unit.IsDead() && !unit.IsDestroyed()) SampleWeapons(unit);
        unit.mUnknown9B2=false;
    }

    // Retain both poses before rotating the actor to a writable copy.
    if (auto& actor=unit.mActor) {
        data.mPoses[1]=actor->mPose;
        data.mPoses[0]=actor->mPrevious;
        actor->AdvancePose();
    }
    if (unit.mLifecycle) {
        for (auto* blip:unit.mLifecycle->mReconBlips)
            if (blip) SetEntityDisplayFlag(*blip,unit.mVariable.mUnknown119);
    }
}

void UpdateUnit(SimFrame& frame,Unit& unit) {                                // 0x79fda0
    auto& data=unit.mUnitVariable;
    data.mFlags68[10]=false;
    auto replace=[&](unsigned slot,const CUnitCommandList& commands) {
        auto& ids=data.mLocalIds[slot];
        ids.ResetStorage();
        AppendUnitIds(ids,commands,[](const CUnitCommand& command) {
            return EntId{unsigned(command.mConstant.mId)};
        });
        data.mFlags68[10]=true;
    };
    auto queue=[&](unsigned slot,CUnitCommandQueue* source) {
        if (!source || !source->Dirty()) return;
        replace(slot,source->mCommands);
        source->ResetDirty();
    };
    queue(0,unit.mCommandQueue);
    queue(1,unit.mAlternateQueue);
    if (auto* builder=unit.mBuilder;builder && builder->Dirty()) {
        replace(2,builder->Commands());
        builder->SetDirty(false);
    }

    auto& out=frame.mUpdates.mUnits.emplace_back();
    out.mId=unit.mConstant.mEntity;
    out.mData=data;
    out.mUnknown458=0x1c;
    data.mFlags68[9]=false;
    data.mFlags68[4]=false;
    Update(frame,unit);
}

void UpdateBlip(SimFrame& frame,ReconBlip& blip) {                             // 0x67b8d0
    auto& sim=*blip.mSim;
    auto viewer=sim.mPreviousFocusArmy;
    auto& intel=blip.mPerArmy.at(viewer);
    auto* source=blip.mSource.Get();
    if (source) {
        auto& vision=blip.mVariable.mAttributes.mWords[0];
        vision=(vision&0x80000000u)|(source->mVariable.mAttributes.mWords[0]&0x7fffffffu);
    }
    auto& unit=frame.mUpdates.mUnits.emplace_back();
    unit.mId=blip.mConstant.mEntity;
    unit.mData=blip.mUnitVariable;
    unit.mData.mPoses=intel.mPoses;
    // Flags are keyed by the army's own index, not its slot in the list.
    auto index=sim.mArmies.at(viewer)->mConstant.mIndex;
    unit.mUnknown458=blip.mPerArmy.at(index).mFlags;
    if (source) unit.mData.mUnknown04[2]=source->mUnitVariable.mUnknown04[2]!=0;

    Update(frame,blip);
    auto& data=frame.mUpdates.mEntities.back().mData;
    data.mMesh=intel.mMesh;
    data.mScmResource=intel.mScmResource;
    data.mUnknown1C[0]=gpg::LoadX87(intel.mHealth);
    data.mUnknown1C[1]=gpg::LoadX87(intel.mMaxHealth);
    data.mUnknown64=gpg::LoadX87(intel.mBuildProgress);
    data.mUnknown115=intel.mDead;
}
} // namespace

void PublishEntity(SimFrame& frame,Entity& entity) {
    if (auto* prop=entity.AsProp()) return PublishProp(frame,*prop);
    if (auto* unit=entity.AsUnit()) SampleUnit(*unit);
    RefreshEntityVisibility(entity);
    auto& data=entity.mVariable;
    if (!entity.mUnknown1A2 && data.mUnknown118) {
        if (!entity.mUnknown1A3) Reveal(frame,entity);
        if (auto* unit=entity.AsUnit()) UpdateUnit(frame,*unit);
        else if (auto* blip=entity.AsBlip()) UpdateBlip(frame,*blip);
        else Update(frame,entity);
    } else if (entity.mUnknown1A3) Hide(frame,entity);

    // Clear one-beat flags only after the snapshot has its own copy.
    data.mUnknown116=false;
    data.mUnknown11A=false;
    if (!entity.mUnknown1A0) entity.mDirty.Unlink();
}
} // namespace Moho
