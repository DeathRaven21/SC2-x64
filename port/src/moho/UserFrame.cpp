#include "MeshBlueprint.h"
#include "MatrixOps.h"
#include "BoundsTree.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "SceneLights.h"
#include "StatValues.h"
#include "EntitySensorWord.h"
#include "UserWorldInput.h"
#include "UISceneInterface.h"
#include "UserHealth.h"
#include "UserUnitVector.h"
#include "UserUnitLua.h"
#include "UserSelectionInsert.h"
extern "C" {
#include <lua.h>
}
#include "UserArmyVector.h"
#include "UIConsole.h"
#include "UserMesh.h"
#include "UserEntityPose.h"
#include "UserMeshSight.h"
#include <cstring>
#include "ScmResource.h"
#include "EntityBlueprint.h"
#include "AniPose.h"
#include <stdexcept>

namespace Moho {

UserFrameReceiver::UserFrameReceiver(UserOrderContext& orders,int width,int height)
    : localArmy(orders.view.army),mOrders(orders),mPlayer(orders.commands.mSource),
      mIndex(orders.entities) {
    if (!orders.rules || orders.player || !orders.armies.empty() || !orders.entities.empty())
        throw std::logic_error("user frame requires rules and an empty player context");
    mScene.Resize(width,height);
    orders.player=&mPlayer;
    orders.view.frames=this;
}

UserFrameReceiver::~UserFrameReceiver() {
    if (mOrders.view.frames==this) mOrders.view.frames=nullptr;
    mOrders.entities.clear();
    mOrders.armies.clear();
    mOrders.player=nullptr;
}

UserFrameReceiver::Record* UserFrameReceiver::FindRecord(const UserEntity& entity) {
    auto it=mRecords.find(entity.mId.value);
    if (it!=mRecords.end() && it->second.object.get()==&entity) return &it->second;
    auto killed=mKilledProps.find(&entity);
    return killed==mKilledProps.end()?nullptr:&killed->second.mapped();
}

VTransform UserFrameReceiver::Interpolate(const UserEntity& entity,float fraction,int bone) {
    auto* record=FindRecord(entity);
    if (!record) return {{1,0,0,0},entity.mPosition};
    auto& r=*record;
    if (bone==-1) return r.pose.Interpolate(r.data,fraction);
    // A complete published pose supplies the transform in this player view.
    // A missing visual or pose falls back to the logical entity transform.
    const auto* poses=UserEntityPoses(r.object.get());
    if (!poses || !r.data.mScmResource || !(*poses)[1]) return r.data.mTransform28;
    auto& pose=*(*poses)[1];
    auto* target=pose.Bone(bone);
    return VTransform::Load(target ? target->World() : pose.mTransform);
}

UserUnit* UserFrameReceiver::FindUnit(EntId id) const {
    auto it=mRecords.find(id.value);
    return it==mRecords.end()?nullptr:dynamic_cast<UserUnit*>(it->second.object.get());
}

UserArmy* UserFrameReceiver::Owner(EntId id) const {                          // 0xaab322
    unsigned index=(id.value>>20)&255;
    return index==255?nullptr:mPlayer.Army(index);
}

void UserFrameReceiver::UpdateArmies(const SimFrame& f) {                     // 0xa8a390
    if (!f.mNewArmies.empty()) {
        if (!mArmies.empty() || f.mNewArmies.size()!=f.mResearchDefinitions.size())
            throw std::logic_error("invalid player army initialization");
        mPlayer.armies=UserArmySlots(f.mNewArmies.size());
        mArmies.resize(f.mNewArmies.size());
        mOrders.armies.resize(f.mNewArmies.size());
        for (std::size_t i=0;i<f.mNewArmies.size();++i) {
            const auto& data=f.mNewArmies[i];
            const auto slot=data.mIndex;                                      // 0xa8a3cd
            if (slot>=mArmies.size() || mArmies[slot])
                throw std::logic_error("invalid player army slot");
            auto& army=mArmies[slot];
            army=std::make_unique<UserArmy>(mPlayer,data);
            mPlayer.armies[slot]=army.get();
            army->InitializeResearch(f.mResearchDefinitions[i]);
            mOrders.armies[slot]=&army->mVariable;
        }
    }
    auto* focus=mPlayer.Army(f.mFocusArmy);
    for (std::size_t i=0;i<f.mResearchChanges.size();++i)
        mArmies.at(i)->ApplyResearch(f.mResearchChanges[i],focus,researchChanged);
    for (std::size_t i=0;i<f.mUpdates.mArmies.size();++i)
        mArmies.at(i)->mVariable=f.mUpdates.mArmies[i];                        // 0xa8a496
}

UserUnit* UserFrameReceiver::Create(const SSTIEntityConstantData& info,
                                    const SSTIUnitConstantData* unitInfo) {
    auto id=info.mEntity;
    auto result=mRecords.try_emplace(id.value);
    if (!result.second) throw std::logic_error("duplicate visible entity");
    auto& record=result.first->second;
    record.constant=info;
    UserUnit* created=nullptr;
    if (unitInfo) {
        auto unit=std::make_unique<UserUnit>();
        unit->mId=id;
        unit->mBlueprint=info.mBlueprint;
        // 0xab56d0. A unit's script table exists before the first snapshot
        // and before any listener sees this player-side instance.
        if (auto* L=mOrders.view.lua) {
            struct Restore {
                lua_State* L;
                int top;
                ~Restore() { lua_settop(L,top); }
            } restore{L,lua_gettop(L)};
            unit->Initialize(UserUnitMethods().Get(L));
        }
        unit->mUnitConstant=*unitInfo;
        unit->InitializeQueues(mOrders.commands,*mOrders.rules,Owner(id));
        created=unit.get();
        record.object=std::move(unit);
    } else {
        record.object=std::make_unique<UserFrameEntity>();
        record.object->mId=id;
        record.object->mBlueprint=info.mBlueprint;
    }
    constexpr unsigned kinds[]={0x100,0x400,0x200,0x100};                      // 0xaab398
    unsigned kind=id.value>>28,army=(id.value>>20)&255;
    record.entry.Attach(mScene,record.object.get(),army|(kind<4?kinds[kind]:0x800));
    mIndex.Show(*record.object);
    return created;
}

bool RefreshUserPoses(UserEntity& entity,const SSTIEntityVariableData& previous,
                      const SSTIEntityVariableData& incoming,float displayScale) {
    // 0xaabbb6. A change to the animation request byte alone does not
    // replace an existing model. A change in the number of tracks does.
    if (previous.mScmResource==incoming.mScmResource && previous.mMesh==incoming.mMesh &&
        previous.mUserAnimations.size()==incoming.mUserAnimations.size()) return false;
    auto* poses=UserEntityPoses(&entity);
    if (!poses) return true;
    const bool unit=entity.ToUserUnit()!=nullptr;
    UserPosePair next{};
    if (incoming.mScmResource && incoming.mMesh && !incoming.mMesh->mLODs.empty() &&
        (unit || incoming.mUnknown11A || !incoming.mUserAnimations.empty())) {
        for (unsigned i=0;i<2;++i) {
            const auto& old=(*poses)[i];
            if (old && old->mMesh && old->mMesh->Skeleton()==incoming.mScmResource->Skeleton())
                next[i]=std::make_shared<CAniPose>(*old);                       // 0xaabe41
            else {
                next[i]=std::make_shared<CAniPose>(displayScale,incoming.mScmResource);
                if (unit) next[i]->SetTransform(i ? incoming.mTransform28 : incoming.mTransform44);
            }
        }
    }
    *poses=std::move(next);
    return true;
}

void UserFrameReceiver::RefreshModelVisibility(const Record& record) const {
    auto& entity=*record.object;
    auto* mesh=UIConsole::Get().LookupMesh(mOrders.view,entity);
    if (auto* unit=entity.ToUserUnit()) {
        if (mesh) mesh->ApplyUnitVisibility(*unit,record.data);
    } else if (auto* other=dynamic_cast<UserFrameEntity*>(&entity)) {
        UserMeshSight sight{mPlayer,FocusArmy(),localArmy,fogOfWar};
        bool bound=mesh && mesh->body;
        sight.Update(other->mModelShown,entity,record.data,
                     bound || (record.data.mScmResource && record.data.mMesh));
        if (bound) mesh->body->shown=other->mModelShown;
    }
}

void UserFrameReceiver::Record::RefreshSelection(float fraction) {
    const auto* bp=object->mBlueprint;
    if (!bp) return;
    gpg::Vector3 scale{bp->mSelectionMeshScaleX,bp->mSelectionMeshScaleY,bp->mSelectionMeshScaleZ};
    gpg::Vector3 offset{bp->mSelectionMeshOffsetX,bp->mSelectionMeshOffsetY,bp->mSelectionMeshOffsetZ};
    if (!draw::CompareVectorBytes(scale,selectionScale) &&
        !draw::CompareVectorBytes(offset,selectionOffset)) return;
    selectionScale=scale;
    selectionOffset=offset;
    if (!entry.Attached()) return;
    auto* mesh=data.mScmResource ? &data.mScmResource->Bounds() : nullptr;
    bounds=draw::Enclose(pose.Selection(data,fraction,mesh,bp));
    entry.Update(bounds);
    entry.Refit();
}

void UserFrameReceiver::Update(const STIEntityUpdate& u,float fraction,
                               Broadcaster<UserUnit*>* healthChanges) {
    auto& record=mRecords.at(u.mId.value);
    auto& entity=*record.object;
    auto* unit=entity.ToUserUnit();
    record.pose.SetScale(u.mData,unit && entity.mBlueprint?entity.mBlueprint->AsUnit():nullptr);
    bool moved=!draw::Equal(record.data.mTransform28,u.mData.mTransform28) ||
               !draw::Equal(record.data.mTransform44,u.mData.mTransform44) ||
               record.data.mUnknown60!=u.mData.mUnknown60;
    bool changed=RefreshUserPoses(entity,record.data,u.mData,record.pose.Scale().x);
    if (record.data.mVisibility!=u.mData.mVisibility) {                        // 0xaabd0e
        if (u.mData.mVisibility==VIZMODE_Intel) mIndex.Track(entity);
        else if (record.data.mVisibility==VIZMODE_Intel) mIndex.Untrack(entity);
    }
    record.data=u.mData;                                                      // 0xaabd4d
    auto& data=record.data;
    const bool focused=unit && Owner(entity.mId)==mPlayer.Army(mOrders.view.army);
    const bool damaged=focused && entity.mHealth>data.mUnknown1C[0];           // 0xaabc8b
    const bool healed=focused && entity.mHealth<data.mUnknown1C[0];            // 0xaabcda
    if (damaged) entity.mLastDamageTick=tick;
    entity.mFlags=unsigned(data.mUnknown18);
    entity.mPosition=data.mTransform28.position;
    entity.mHealth=data.mUnknown1C[0];
    entity.mMaxHealth=data.mUnknown1C[1];
    entity.mBeingBuilt=data.mUnknown114;
    entity.mDead=data.mUnknown115;
    entity.mFlag15E=data.mUnknown116;
    entity.mLayer=data.mLayer;
    if (unit) {
        if (damaged) UserUnitDamaged(*unit,mOrders.view.lua,healthChanges);     // 0xaabd60
        if (healed) UserUnitHealed(*unit,healthChanges);                        // 0xaabd70
        unit->mAttachedTo=data.mUnknown68;
        unit->mAttachmentCount=unsigned(data.mAttachments.size());
        unit->mVisionFrom=data.mTransform44.position;
        unit->mEntityAttributes=data.mAttributes;
    }
    if (data.mStrings) {
        if (!record.ambient)
            record.ambient=CUserSoundManagerImpl::Get().CreateAmbient(data,record.pose); // 0xaac125
    } else record.ambient.reset();                                            // 0xaac13b
    // The frame's new fog setting takes effect after this pass. Unit handles
    // are allocated here too, but Advance fills them once the queues settle.
    if (fogOfWar && vision) {                                                 // 0xaac155
        auto& handle=unit ? unit->mVision : record.vision;
        const unsigned radius=data.mAttributes.mWords[0]&0x7fffffffu;
        if (handle && !handle->Get()) handle.reset();
        if (radius && !handle) handle=vision->Create({},{});
        if (handle && !unit) {
            auto* owner=Owner(entity.mId);
            bool ally=owner && EntitySensorEnabled(data.mAttributes,INTEL_Vision) &&
                      (int(localArmy)<0 || owner->IsAlly(localArmy));
            auto& from=data.mTransform44.position;
            handle->Update({from.x,from.z},{entity.mPosition.x,entity.mPosition.z},float(radius),ally);
        }
    }
    RefreshModelVisibility(record);                                            // 0xaabfe3
    record.RefreshSelection(fraction);
    if (!moved && !changed) return;
    record.pose.Invalidate();                                                 // 0xaac03a
    if (data.mScmResource) {
        record.bounds=draw::Enclose(record.pose.Selection(data,fraction,&data.mScmResource->Bounds(),
                                                          entity.mBlueprint));
        record.entry.Update(record.bounds);
        record.entry.Refit();
    } else {
        record.bounds={entity.mPosition,entity.mPosition};                     // 0xaac094
        record.entry.Update(record.bounds);
    }
}

void UserFrameReceiver::Hide(EntId id) {
    auto it=mRecords.find(id.value);
    if (it==mRecords.end()) return;
    mIndex.Hide(*it->second.object);
    // Remove the ID before notification but keep the old object and its
    // weak links alive until selection callbacks have finished.
    auto node=mRecords.extract(it);
    auto* unit=node.mapped().object->ToUserUnit();
    if (!unit) return;
    mUnitRemoved.Notify(unit);                                                // 0xa8aa38, 0xa8f770
    unit->LeaveArmy(Owner(id));                                               // 0xab5da0
    auto next=unit->mUnitVariable.mUnknown74;
    if (next.value==0xf0000000u) return;
    UserSelection selection;
    for (const auto& entry:mOrders.view.selected)
        if (auto* entity=entry.second.Get()) InsertUserSelection(selection,entity,entity);
    if (!selection.count(unit)) return;
    auto found=mOrders.entities.find(next.value);
    if (found==mOrders.entities.end() || !found->second) return;
    auto* replacement=found->second;
    InsertUserSelection(selection,replacement,replacement);
    mOrders.Select(selection);
    if (auto* target=replacement->ToUserUnit())
        target->InheritSelectionSets(unit,mOrders.view.lua);
}

void UserFrameReceiver::UpdateCommands(const STISnapshotVectors& u) {
    auto& db=mOrders.commands;
    for (auto& update:u.mCommands) {
        auto* cmd=db.Find(unsigned(update.mId));
        if (cmd) cmd->Apply(update.mData);
    }
    // Loss of visibility drops the object. Only a removal releases the ID.
    for (int id:u.mHiddenCommandIds) db.mCommands.erase(unsigned(id));
    db.Remove(u.mRemovedCommandIds);                                          // 0xa8ab73
    auto& research=mPlayer.research;
    for (auto& update:u.mResearch) {
        auto* cmd=research.Find(update.mId);
        if (cmd) cmd->Apply(update.mData);
    }
    for (auto id:u.mHiddenResearchIds) research.mCommands.erase(id);
    research.Remove(u.mRemovedResearchIds);                                   // 0xa8ac93
}

void UserFrameReceiver::Apply(const SimFrame& f) {
    ApplyAt(f,1);
}

void UserFrameReceiver::Apply(const SimFrame& f,Broadcaster<UserUnit*>* healthChanges) {
    ApplyAt(f,1,healthChanges);
}

bool UserFrameReceiver::UIHidden() const { return services && services->uiHidden; }

void UserFrameReceiver::ApplyAt(const SimFrame& f,float fraction,Broadcaster<UserUnit*>* healthChanges) {
    const bool firstStop=f.mStopped && !stopped;
    stopped|=f.mStopped;
    if (auto* world=mOrders.view.world; firstStop && world)
        world->selection.allowFocusChange=true;                                // 0xa89f7e..0xa89fc9
    auto* camera=services ? services->Begin(f,firstStop):nullptr;
    beat=f.mBeat;
    tick=f.mTick;
    tickComplete=f.mTickComplete;
    this->fraction=fraction;
    // 0xa8a0a0. Keep the old local army while an eligible human
    // ally can provide vision after the focus changes to observer.
    if (f.mFocusArmy!=~0u) localArmy=f.mFocusArmy;
    else if (localArmy!=~0u) {
        bool keep=false;
        for (auto* army:mPlayer.armies) {
            if (!army || army->mVariable.mUnknown160 || army->mConstant.mIndex==localArmy) continue;
            if (army->IsAlly(localArmy) && !_stricmp(army->mVariable.mPersonality.c_str(),"Human")) {
                keep=true;
                break;
            }
        }
        if (!keep) localArmy=~0u;
    }
    if (mOrders.view.army!=f.mFocusArmy) {
        mOrders.view.army=f.mFocusArmy;
        mOrders.Select({},true);                                               // 0xa8a16e
    }
    auto& sound=CUserSoundManagerImpl::Get();
    sound.Queue(f.mUpdates.mSounds);                                          // 0xa8a1cd
    if (services) services->Visuals(f);
    UpdateArmies(f);
    for (auto& e:f.mNewEntities) Create(e,nullptr);
    std::vector<UserUnit*> created;
    ReserveUserUnits(created,f.mNewUnits.size());                              // 0xa8a570
    for (auto& item:f.mNewUnits)
        InsertUserUnit(created,created.size(),Create(item.mEntity,&item.mUnit));
    // Unit queues contain weak links to commands. Establish both command
    // databases before translating the queue IDs on this very same frame.
    const auto& u=f.mUpdates;
    for (auto& data:u.mNewCommands) mOrders.commands.Create(data,false,0);       // 0xa8a699
    for (auto& data:u.mNewResearch) mPlayer.research.Create(data,false,0);       // 0xa8a6f9
    for (auto& update:u.mUnits) {
        auto* unit=FindUnit(update.mId);
        if (!unit) throw std::logic_error("missing visible unit");
        unit->Apply(mOrders,update.mData,update.mUnknown458);                   // 0xa8a780
    }
    for (auto& update:u.mEntities) Update(update,fraction,healthChanges);
    // Observers see every new unit's first state and queue, in creation
    // order, before this frame hides any of the previous entities.
    for (auto* unit:created) mUnitCreated.Notify(unit);                         // 0xa8a832, 0xa8f610
    for (auto id:f.mKilledProps) {                                           // 0xa8a847
        auto it=mRecords.find(id.value);
        if (it==mRecords.end()) continue;
        auto* prop=it->second.object.get();
        mIndex.Kill(*prop);
        mKilledProps.emplace(prop,mRecords.extract(it));
    }
    for (const auto& [id,pose]:f.mEntityPoses) {                                 // 0xa8a930
        auto found=mRecords.find(id.value);
        if (found==mRecords.end()) continue;
        auto& r=found->second;
        if (!r.data.mMesh || !r.data.mScmResource) continue;
        if (auto* poses=UserEntityPoses(r.object.get())) *poses={pose,pose};    // 0xaab7d0
    }
    for (auto id:f.mHiddenEntities) Hide(id);                                 // 0xa8a992
    UpdateCommands(u);
    sound.TickAmbient();                                                      // 0xa8ac99
    // Query the registry per record. A handler can change which scene
    // receives the next request in this frame.
    for (const auto& request:f.mSceneRequests) {                             // 0xa8aca7
        if (auto* scene=UISceneInterface::Find(request.mName.Data()))
            scene->OnRequest(request);
    }
    if (services && services->lights) services->lights->Apply(f);                // 0xa8ad44
    if (auto refresh=mOrders.refresh.lock()) *refresh=true;                      // 0xa8adaf
    if (services) services->Sync(f,mOrders,camera);
    if (auto* world=mOrders.view.world)
        world->pad.firstBlock=f.mPausedBy!=-1;                                // 0xa8b083
    mCurrentRequest=f.mCurrentRequest;                                        // 0xa8b089
    mPendingRequest=f.mPendingRequest;                                        // 0xa8b0f4
    fogOfWar=f.mFogOfWar;                                                     // 0xa8b15f
    UserMeshSight sight{mPlayer,FocusArmy(),localArmy,fogOfWar};
    if (services) services->UpdateWorld(f,sight,mOrders,firstStop);
    // Advance the unit tickers in the same spatial query order as the
    // original. Intel-dependent visibility follows the retired prop pass.
    {
        gpg::fastvector_n<void*,100> tickers;
        mScene.Query(0x100,tickers);                                           // 0xa8b490
        auto& stats=EngineStats::Get();
        {
            std::lock_guard guard(stats.mMutex);
            bool created=false;
            auto* item=stats.FindUnlocked("UserSync_SessionTick_NumTickers",true,&created);
            if (created) item->SetType(STAT_TYPE_INT);
            item->mValue.store(int(tickers.size()));
        }
        for (auto* item:tickers)
            if (auto* unit=static_cast<UserEntity*>(item)->ToUserUnit())
                unit->Advance(beat,Owner(unit->mId),fogOfWar ? vision:nullptr,localArmy);
    }
    UserEntityIndex::Visit(mIndex.killed,[&](UserEntity& prop) {               // 0xa8b572
        if (sight.ShouldReleaseProp(prop)) mKilledProps.erase(&prop);
    });
    UserEntityIndex::Visit(mIndex.intel,[&](UserEntity& entity) {              // 0xa8b5c9
        if (auto* record=FindRecord(entity)) RefreshModelVisibility(*record);
    });
    mOrders.commands.Advance(beat);                                            // 0xa8b669
    if (auto* world=mOrders.view.world; world && world->pad.secondActive &&
        int(beat-world->pause.beat)>=0) world->pad.secondActive=false;          // 0xa8b66e
    mOrders.RefreshSelection();                                                // 0xa8b690
    if (services) services->NotifyBeat();
    if (f.mArmyStatsSyncRequested) mArmyScores=f.mArmyScores;                  // 0xa8b6b2
    if (services) services->Scores(f,mArmyScores);
}
} // namespace Moho
