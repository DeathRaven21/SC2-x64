#pragma once
#include "EntitySet.h"
#include "Broadcaster.h"
#include "SimulationCoords.h"
#include "TransformReflect.h"
#include "gpg/Geometry.h"
#include <stdexcept>
#include <memory>

namespace Moho {
class RUnitBlueprint;
class Unit;

class IFormationInstance;
enum EAiTransportEvent : int {
    AITRANSPORTEVENT_LoadFailed=0,
    AITRANSPORTEVENT_Load=0,
    AITRANSPORTEVENT_Unload=1
};

class IAiTransport : public Broadcaster<EAiTransportEvent> {
public:
    virtual ~IAiTransport() { UnlinkSentinel(); }                           // 0x6a2430, 0x6a2450
    virtual bool IsTeleporter() const=0;                                      // +0x08
    virtual bool IsTerminus() const=0;                                        // +0x0c
    virtual UnitSet GetCargo(bool)=0;                                         // +0x10
    virtual bool CanLoad(const RUnitBlueprint*) const=0;                      // +0x2c
    virtual void ResetPickup()=0;                                             // +0x8c
    virtual bool Teleport(gpg::Vector3 position)=0;                           // +0xb4
    virtual bool CanLoadUnit(Unit*) {                                         // +0x28
        throw std::logic_error("transport has no unit load implementation");
    }
    virtual bool UseCommandGoal() const {                                     // +0x04
        throw std::logic_error("transport unload goal selector not configured");
    }
    virtual void Detach(Unit*) {                                              // +0x38
        throw std::logic_error("transport detach not configured");
    }
    virtual bool Contains(Unit*) const {                                      // +0x7c
        throw std::logic_error("transport membership query not configured");
    }
    virtual UnitSet DetachAll(bool) {                                          // +0x3c
        throw std::logic_error("transport cargo release unavailable");
    }
    virtual void SetLinkedUnit(Unit*) {                                      // +0xb8
        throw std::logic_error("transport beacon link not configured");
    }
    virtual bool HasPending(Unit*) const { return false; }                     // +0x40
    virtual bool ActivePending(Unit*) const { return false; }                  // +0x4c
    virtual void RemovePending(Unit*,bool) {                                  // +0x18
        throw std::logic_error("transport pending list unavailable");
    }
    virtual void AddToStorage(Unit&) {                                        // +0x68
        throw std::logic_error("transport storage unavailable");
    }
    virtual void CancelPickup(Unit&) {                                        // +0x88
        throw std::logic_error("transport pickup queue unavailable");
    }
    virtual void PlanLoading(const UnitSet&,SCoordsVec2) {                     // +0x14
        throw std::logic_error("transport pickup planning unavailable");
    }
    virtual int CountPending() const { return 0; }                             // +0x20
    virtual void ActivatePending() {}                                         // +0x48
    virtual gpg::Vector3 LoadHeading() const { return {}; }                    // +0x64
    virtual bool CanStore(const RUnitBlueprint&) const { return false; }        // +0x80
    virtual int ReservePickup(Unit&,gpg::Vector3&,gpg::Vector3&,float&) {      // +0x84
        throw std::logic_error("transport pickup reservation unavailable");
    }
    virtual void RemoveWaiting(Unit*) {}                                      // +0xa0
    virtual UnitSet Waiting() const { return {}; }                             // +0xa4
    virtual IFormationInstance* WaitingFormation() const { return nullptr; }                     // +0xa8
    virtual void SetWaiting(const UnitSet&) {}                                // +0xac
    virtual void ClearWaiting() {}                                            // +0xb0
    virtual gpg::Vector3 BeaconPosition() { return {}; }                       // +0xbc
    virtual void RemoveFromStorage(Unit&) {                                   // +0x6c
        throw std::logic_error("transport storage release unavailable");
    }
    virtual bool Attach(Unit&) {                                              // +0x34
        throw std::logic_error("transport attachment unavailable");
    }
    virtual int ReservedBone(Unit*) const { return -1; }                       // +0x50
    virtual VTransform BoardingPose(Unit*) const {                             // +0x5c
        throw std::logic_error("transport boarding pose unavailable");
    }
    virtual gpg::Vector3 BoardingDirection(Unit*) const { return {}; }         // +0x60
    virtual gpg::Vector3 BoardingPoint(Unit*) const { return {}; }             // +0x58
    virtual bool Reserve(Unit&,int=-1) { return false; }                       // +0x30
    virtual VTransform LaunchFromStorage(Unit&) {                              // +0x70
        throw std::logic_error("transport launch unavailable");
    }
    virtual UnitSet Stored() const { return {}; }                             // +0x78
    virtual int StorageSlots() const { return 0; }                             // +0x94
    virtual int FreeSlots() const { return StorageSlots(); }                  // +0x98
    virtual void PruneReservations() {}                                       // +0x90
    virtual bool BeaconIdle() const {                                        // +0xc4
        throw std::logic_error("transport beacon status unavailable");
    }
};

std::unique_ptr<IAiTransport> CreateAiTransport(Unit&);                         // 0x6a7240
} // namespace Moho
