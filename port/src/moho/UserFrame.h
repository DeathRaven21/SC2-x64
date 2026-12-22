#pragma once
#include "SimFrame.h"
#include "UserOrder.h"
#include "UserEntityIndex.h"
#include "SpatialTree.h"
#include "UserBounds.h"
#include "UserResearch.h"
#include "UserSound.h"
#include "UIClock.h"
#include <memory>

namespace Moho {
struct UserFrameServices;

// Objects belong to the player session. Simulation entities can already
// have been retired by the time the frame reaches the user thread.
class UserFrameReceiver {
public:
    struct Record {
        SSTIEntityConstantData constant;
        SSTIEntityVariableData data;
        std::unique_ptr<UserEntity> object;
        mutable UserBounds pose;                                             // interpolation cache
        gpg::AxisAlignedBox bounds{};
        SpatialTreeEntry entry;
        gpg::Vector3 selectionScale{1,1,1},selectionOffset{};
        AmbientHandle ambient;                                               // +0x1a4, borrows data and pose
        std::unique_ptr<VisionDB::Handle> vision;                              // +0x18, non-units
        void RefreshSelection(float fraction);                                 // 0xaac310
    };
    UserFrameReceiver(UserOrderContext&,int width,int height);
    ~UserFrameReceiver();
    UserFrameReceiver(const UserFrameReceiver&)=delete;
    UserFrameReceiver& operator=(const UserFrameReceiver&)=delete;
    void Apply(const SimFrame&);
    void Apply(const SimFrame&,Broadcaster<UserUnit*>* healthChanges);
    void ApplyAt(const SimFrame&,float fraction,Broadcaster<UserUnit*>* healthChanges=nullptr);
    const std::map<unsigned,Record>& Entries() const { return mRecords; }
    SpatialTree& Scene() { return mScene; }
    const SpatialTree& Scene() const { return mScene; }
    UserEntity* Pick(const draw::Camera&,draw::Point2 screen,float distance,
                     float radius=4,float fraction=1);                         // 0xc21830
    const VTransform* GetTransform(const UserUnit& unit) {                       // 0xab5120
        auto* record=FindRecord(unit);
        return record ? &record->data.mTransform28 : nullptr;
    }
    VTransform Interpolate(const UserEntity&,float fraction,int bone=-1);
    bool ModelBounds(const UserUnit&,draw::Box3f&,float fraction=1);
    std::vector<UserEntity*> Visible(const draw::Camera&) const;
    UserUnit* FindUnit(EntId) const;
    void RefreshModelVisibility(const Record&) const;                         // 0xa8b5fe, 0xa8cd40
    UserArmyContext& Player() { return mPlayer; }
    const UserArmyContext& Player() const { return mPlayer; }
    Broadcaster<UserUnit*>& UnitCreated() { return mUnitCreated; }             // +0x10

    Broadcaster<UserUnit*>& UnitRemoved() { return mUnitRemoved; }             // +0x20
    VisionDB* vision=nullptr;                                                 // optional, borrowed
    void (*researchChanged)(unsigned)=nullptr;
    unsigned beat=0;
    int tick=0;
    bool stopped=false;
    bool fogOfWar=true;                                                        // 0x15268bb
    unsigned localArmy=~0u;                                                    // +0x4c4
    const ArmyScoreTable& ArmyScores() const { return mArmyScores; }
    ArmyScoreTable CopyArmyScores() const { return mArmyScores; }              // 0xad4570
    std::shared_ptr<draw::DebugDraw> CurrentRequest() const { return mCurrentRequest; } // 0x9fde70
    std::shared_ptr<draw::DebugDraw> PendingRequest() const { return mPendingRequest; } // 0x9fdea0
    bool UIHidden() const;                                                     // 0xbc12d0
    unsigned FocusArmy() const { return mOrders.view.army; }
private:
    UserOrderContext& mOrders;
    UserArmyContext mPlayer;
    std::vector<std::unique_ptr<UserArmy>> mArmies;
    SpatialTree mScene;                                                        // outlives all entries
    std::map<unsigned,Record> mRecords;
    // A killed prop can outlive its ID while outside the viewer's vision.
    // Extracted nodes retain their spatial entry addresses until removal.
    std::map<const UserEntity*,decltype(mRecords)::node_type> mKilledProps;          // +0x448
    ArmyScoreTable mArmyScores;                                               // +0x568
    std::shared_ptr<draw::DebugDraw> mCurrentRequest,mPendingRequest;          // +0x430,+0x438
    Broadcaster<UserUnit*> mUnitCreated;
    Record* FindRecord(const UserEntity&);
    UserArmy* Owner(EntId) const;
    void UpdateArmies(const SimFrame&);
    UserUnit* Create(const SSTIEntityConstantData&,const SSTIUnitConstantData*);
    void Update(const STIEntityUpdate&,float fraction,Broadcaster<UserUnit*>*);
    void Hide(EntId);
    void UpdateCommands(const STISnapshotVectors&);
public:
    float fraction=1;                                                       // +0x47c
    bool tickComplete=false;                                                // +0x478
    UIClock Clock() const { return {&tick,&fraction}; }
    float GameTime() const { return Clock().GetGameTimeSeconds(); }          // 0xa8c1a0
private:
    Broadcaster<UserUnit*> mUnitRemoved;
public:
    UserFrameServices* services=nullptr;                                       // borrowed from the session
private:
    UserEntityIndex mIndex;
};
} // namespace Moho
