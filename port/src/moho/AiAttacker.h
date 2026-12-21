#pragma once
#include "Broadcaster.h"
#include "gpg/Geometry.h"
#include "ScopedWeakPtr.h"
#include "gpg/managed_fastvector.h"
#include <stdexcept>
#include <string>

namespace Moho {
struct SCommandTarget;
class UnitWeapon;
class RWeaponBlueprint;
class Entity;
class Unit;
enum EProjectileImpactEvent : int;
template<class Event> class ManyToOneBroadcaster;

enum EAiAttackerEvent : int {
    AIATTACKEVENT_AcquiredDesiredTarget=1,
    AIATTACKEVENT_OutOfRange=2,
    AIATTACKEVENT_Success=4
};

class IAiAttacker : public Broadcaster<EAiAttackerEvent> {
public:
    // 0x692740 removes only the owner. Other listeners remain linked
    // to one another until they unsubscribe or join a different attacker.
    virtual ~IAiAttacker() { UnlinkSentinel(); }
    virtual void SetDesiredTarget(const SCommandTarget&)=0;                   // +0x24
    virtual unsigned WeaponCount() const=0;                                  // +0x18
    virtual UnitWeapon* WeaponAt(unsigned) const=0;                          // +0x1c
    virtual const SCommandTarget& DesiredTarget() const {                    // +0x28
        throw std::logic_error("attacker target unavailable");
    }
    using Candidates=gpg::managed_fastvector<ScopedWeakPtr<Entity>>;
    virtual Entity* ChooseTarget(UnitWeapon&,const Candidates&,float,bool) {  // +0x38
        throw std::logic_error("attacker target selection unavailable");
    }
    virtual bool UsesMeleeRange() const { return false; }                     // +0xa4
    // The default attacker has no matching target-selection tasks.
    virtual void SetTargetTaskWaiting(UnitWeapon&,bool) {}                    // +0xa0
    virtual UnitWeapon* WeaponByLabel(const std::string&) const {             // +0x20
        throw std::logic_error("weapon label lookup unavailable");
    }
    virtual UnitWeapon* PrimaryWeapon() const { return nullptr; }             // +0x44
    virtual void SetPrimaryWeapon(UnitWeapon*) {                              // +0x48
        throw std::logic_error("primary weapon selection unavailable");
    }
    virtual void SetAttackEnabled(bool) {                                     // +0x98
        throw std::logic_error("attack toggle unavailable");
    }
    virtual const SCommandTarget* BodyTarget(UnitWeapon*& out) const;          // +0x70, 0x694290
    virtual float TrackingRadius() const {                                    // +0x4c
        throw std::logic_error("attacker tracking radius unavailable");
    }
    virtual UnitWeapon* AddWeapon(const RWeaponBlueprint&) {                  // +0x14
        throw std::logic_error("weapon creation unavailable");
    }
    virtual void OnHaltFire() {}                                              // +0x2c
    virtual void OnDestroy() {}                                               // +0x04
    virtual void Monitor(UnitWeapon&,ManyToOneBroadcaster<EProjectileImpactEvent>*) {} // +0x88
    // An empty attacker has no weapon to bring into range or fire.
    virtual void ResetEvent() {}                                              // +0x74
    virtual bool BeyondGuardRadius(const SCommandTarget&) const { return false; } // +0x7c
    virtual bool InRange(const UnitWeapon*,const SCommandTarget&) const { return false; } // +0x58
    virtual bool InRadius(gpg::Vector3) const { return false; }               // +0x54
    virtual bool InHoverRange(const SCommandTarget&) const { return false; }   // +0x60
    virtual bool TooClose(const SCommandTarget&) const { return false; }       // +0x64
    virtual bool TrajectoryClear(UnitWeapon&,const SCommandTarget&) const { return false; } // +0x68
    virtual void AssignFocus(Entity*) {}                                      // +0x90
    UnitWeapon* SelectWeapon(const Unit&,const SCommandTarget&) const;         // +0x40, 0x693bc0
    bool CanTargetEntity(const Unit&,Entity*) const;                          // +0x34, 0x693d90
    bool CanTarget(const Unit&,const SCommandTarget&) const;                 // +0x30, 0x693e70
    bool InRange(const Unit&,const SCommandTarget&) const;                   // +0x5c, 0x693f50
    bool HasEnabledWeapon(unsigned mask) const;                              // 0x693d30
    void ClearTarget();                                                       // 0x692760
};
} // namespace Moho
