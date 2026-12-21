#pragma once
#include "AiTransport.h"
#include "Formation.h"
#include "SimulationCoords.h"
#include "TransformReflect.h"
#include <map>
#include <string>
#include <vector>

namespace Moho {
// The original embeds this block at +0xc0. Keeping the data together gives
// its serializer the live UnitSet node, preserving its entity DB linkage.
struct STransportPickUpInfo {
    SCoordsVec2 mLoadCenter{};
    VTransform mLoadPose{{0,0,0,0},{}};
    UnitSet mPending;                                                         // +0x28
    bool mPendingActive=false;                                                // +0x50
};

class CAiTransportImpl final : public IAiTransport,public STransportPickUpInfo {
public:
    CAiTransportImpl()=default;                                               // 0x6a3a60
    explicit CAiTransportImpl(Unit&);                                         // 0x6a3cb0
    ~CAiTransportImpl() override;                                             // 0x6a41c0
    bool UseCommandGoal() const override { return mStaging; }                 // 0x6a4520
    bool IsTeleporter() const override { return mTeleporter; }                // 0x6a4530
    bool IsTerminus() const override { return mTerminus; }                    // 0x6a4540
    UnitSet GetCargo(bool) override;                                          // 0x6a4550
    bool CanLoadUnit(Unit*) override;                                         // 0x6a4d90
    bool CanLoad(const RUnitBlueprint*) const override;                       // 0x6a5190
    void Detach(Unit* u) override { if (u) TryDetach(*u); }
    bool TryDetach(Unit&);                                                    // 0x6a5480
    UnitSet DetachAll(bool dying) override;                                   // 0x6a56e0
    bool HasPending(Unit*) const override;                                    // 0x6a2d50
    void RemovePending(Unit*,bool) override;                                  // 0x6a48f0
    void ActivatePending() override { mPendingActive=true; }                  // 0x6a5b80
    bool ActivePending(Unit* u) const override { return mPendingActive && HasPending(u); } // 0x6a5b90
    bool Contains(Unit*) const override;                                      // 0x6a66c0
    void ResetPickup() override;                                              // 0x6a6670
    bool Teleport(gpg::Vector3) override;                                     // 0x6a6730
    void SetLinkedUnit(Unit*) override;                                       // 0x6a6a90
    void DestroyBeacon();                                                     // 0x6a6ab0

    int FreeSlots() const override;                                                    // 0x6a66f0
    int StorageSlots() const override { return mSlots; }                               // 0x6a6700
    void SetStorageSlots(int);                                                // 0x6a6710
    bool Compatible(const RUnitBlueprint&) const;                             // 0x6a50a0
    struct Bone {
        int index=0;
        gpg::Vector3 position{};
        float value=0;                                                        // +0x10
    };
    using Bones=std::vector<Bone>;
    void InitBones();                                                         // 0x6a3160
    Bones AttachmentPoints(const std::string&) const;                         // 0x6a5110
    struct Attachment {
        int index=0;
        ScopedWeakPtr<Unit> unit;
        int childBone=0;
    };

    const Attachment* Reservation(Unit*) const;                               // 0x6a3880
    bool Reserve(Unit&,int preferred=-1) override;                            // 0x6a5290
    void PruneReservations() override;                                                 // 0x6a49e0
    void Board(Unit&,int parentBone,int childBone);                           // 0x6a38b0
    bool Attach(Unit&) override;                                              // 0x6a5420
    int CountPending() const override;                                        // 0x6a4ab0
    void PlanLoading(const UnitSet&,SCoordsVec2) override;                    // 0x6a46b0
    UnitSet Pending() const;                                                  // 0x6a4af0
    int ReservedBone(Unit*) const override;                                   // 0x6a5d10
    VTransform BoardingPose(Unit*) const override;                            // 0x6a5e40
    gpg::Vector3 BoardingDirection(Unit*) const override;                      // 0x6a5eb0
    gpg::Vector3 BoardingPoint(Unit*) const override;                         // 0x6a5d30
    SOCellPos BoardingCell(Unit&) const;                                      // 0x6a5bc0
    SOCellPos LoadingCell(Unit&) const;                                       // 0x6a4bb0

    bool CanStore(const RUnitBlueprint&) const override;                      // 0x6a6460
    int ReservePickup(Unit&,gpg::Vector3&,gpg::Vector3&,float&) override;     // 0x6a64b0
    void CancelPickup(Unit&) override;                                        // 0x6a6620
    void AddToStorage(Unit&) override;                                        // 0x6a5fc0
    void RemoveFromStorage(Unit&) override;                                   // 0x6a6260
    VTransform LaunchFromStorage(Unit&) override;                             // 0x6a6100
    UnitSet EmptyStorage();                                                   // 0x6a6310
    UnitSet Stored() const override { return mStored; }                                // 0x6a6440
    gpg::Vector3 BeaconPosition() override;                                   // 0x6a6b50
    Unit* LinkedUnit() const { return mLinkedUnit.Get(); }                    // 0x6a6c00
    bool BeaconIdle() const override;                                         // 0x6a6c10

    gpg::Vector3 LoadHeading() const override { return mLoadHeading; }        // 0x6a5f90
    void RemoveWaiting(Unit* u) override { mWaiting.Erase(u); }               // 0x6a4490
    UnitSet Waiting() const override { return mWaiting; }                     // 0x6a4470
    IFormationInstance* WaitingFormation() const override {                    // 0x6a44a0
        return mWaitingFormation ? mWaitingFormation.get():mBorrowedFormation;
    }
    void SetWaiting(const UnitSet& set) override { mWaiting=set; }            // 0x6a44b0
    void ClearWaiting() override;                                             // 0x6a44d0

    Unit* mUnit=nullptr;                                                              // +0x0c
    ScopedWeakPtr<Unit> mLinkedUnit;                                           // +0x10
    bool mStaging=false,mTeleporter=false,mTerminus=false;
    int mMode=0;
    unsigned mLandingIndex=0,mLaunchIndex=0;                                   // +0x20, +0x24
    int mPickupDelay=0;                                                       // +0x28
    int mUsed=0,mReserved=0,mSlots=0;
    UnitSet mWaiting,mStored,mPickup;                                         // +0x38, +0x60, +0x88
    std::vector<Attachment> mAttached;                                         // +0xb0
    std::map<std::string,Bones> mBones;                                       // +0x128
    Bones mLanding,mLaunching;                                               // +0x134, +0x144
    gpg::Vector3 mLoadHeading{};                                              // +0x11c
    // ClearWaiting deletes a locally installed formation. A loaded +0x118
    // uses an unowned reference to a formation tracked by a separate owner.
    std::unique_ptr<IFormationInstance> mWaitingFormation;
    IFormationInstance* mBorrowedFormation=nullptr;
};
} // namespace Moho
