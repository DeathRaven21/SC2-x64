#pragma once
#include "AiNavigatorEnums.h"
#include "UnitEnums.h"
#include "Broadcaster.h"
#include "MathReflect.h"
#include "SimulationCoords.h"
#include "ScopedWeakPtr.h"
#include "ScriptObject.h"
#include <memory>
#include <stdexcept>

namespace Moho {
class Unit;
class Entity;
struct NavigationGoal;

// The command-facing navigator is separate from the lower-level
// NavigationAgent at Unit +0x768.
class IAiNavigator : public Broadcaster<EAiNavigatorEvent> {
public:
    virtual ~IAiNavigator()=default;
    virtual void SetSpeedThroughGoal(bool)=0;                                  // +0x28
    virtual EAiNavigatorStatus GetStatus() const=0;                            // +0x3c
    virtual void AbortMove(bool)=0;                                            // +0x20
    virtual bool GetSpeedThroughGoal() const=0;                               // +0x2c
    virtual bool SetGoal(const NavigationGoal&,bool) {                         // +0x10
        throw std::logic_error("navigator goal dispatch unavailable");
    }
    virtual bool SetGoalXZ(const Vector2f&,bool) {                            // +0x08
        throw std::logic_error("navigator point dispatch unavailable");
    }
    virtual bool UpdateGoal(const gpg::Vector3&) {                            // +0x14
        throw std::logic_error("navigator goal change unavailable");
    }
    virtual Vector2f GoalPosition() const {                                    // +0x34
        throw std::logic_error("navigator goal unavailable");
    }
    virtual void SetMoving(bool moving) noexcept { mMoving=moving; }           // +0x44
    virtual bool IsMoving() const { return mMoving; }                          // +0x48
    virtual void SetSyncCell(SOCellPos value) { mSyncCell=value; }            // +0x54, 0x660700
    virtual SOCellPos GetSyncCell() const { return mSyncCell; }                // +0x58, 0x660710
    virtual bool HasSyncCell() const {                                        // +0x5c, 0x660720
        return mSyncCell.x!=-1 || mSyncCell.z!=-1;
    }
    virtual void ClearSyncCell() { mSyncCell={-1,-1}; }                        // +0x60, 0x660730
    // All four observed vtables use the same two reserved slots.
    void Reserved64() {}                                                       // 0x65f6c0
    int Reserved68() const { return 0; }                                      // 0x65f6d0
    virtual bool SetGoalXYZ(const gpg::Vector3&,bool) {                       // +0x0c
        throw std::logic_error("navigator 3D point dispatch unavailable");
    }
    virtual bool IsIdle() const { return GetStatus()==AINAVSTATUS_Idle; }     // +0x4c
    virtual void Track(Entity*) {                                             // +0x18
        throw std::logic_error("navigator entity tracking unavailable");
    }
    virtual bool CheckArrival() {                                             // +0x1c
        throw std::logic_error("navigator arrival check unavailable");
    }
    virtual void NotifyReset() { Notify(EAiNavigatorEvent(3)); }              // +0x24, 0x660660
    virtual gpg::Vector3 CurrentGoal() const {                                 // +0x30
        throw std::logic_error("navigator goal lookup unavailable");
    }
    virtual bool IsSteering() const { return GetStatus()==AINAVSTATUS_Steering; } // +0x40
    virtual bool ReachedGoal() const {                                        // +0x50
        throw std::logic_error("navigator arrival query unavailable");
    }
    virtual SOCellPos GoalCell() const {                                      // +0x38
        throw std::logic_error("navigator cell lookup unavailable");
    }
private:
    bool mMoving=false;
    SOCellPos mSyncCell{-1,-1};                                               // +0x5c, sentinel 0x152b26c
};

class CAiNavigatorImpl : public IAiNavigator, public CTask, public CScriptObject {
public:
    CAiNavigatorImpl();
    explicit CAiNavigatorImpl(Unit&);
    ~CAiNavigatorImpl() override;
    int Execute() override;
    gpg::RType* GetClass() const override;                                     // 0x660220
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x660240
    Unit* GetUnit() const { return mUnit; }                                    // 0x6604a0
    void PushTable(lua_State*) const;
    static int InstanceCount();
    EAiNavigatorStatus GetStatus() const override { return mStatus; }           // 0x6606f0
    bool GetSpeedThroughGoal() const override;                                // 0x661200, 0x662110
    bool IsIdle() const override { return mStatus==AINAVSTATUS_Idle; }                 // 0x660b20 / 0x661a70
    void SetMoving(bool) noexcept override;                                   // 0x660ae0
    bool IsMoving() const override;                                            // 0x660b00 / 0x661a50
    Vector2f GoalPosition() const override;                                    // 0x660b30 / 0x6619e0
    void AbortMove(bool) override;                                            // 0x660680
    virtual bool MakeIdle();                                                  // +0x70, 0x660640
    ScopedWeakPtr<Entity> mTracked;                                           // +0x64
    gpg::Vector3 mGoal{};                                                     // land +0x6c, air +0x78
    EAiNavigatorStatus mStatus{};                                              // +0x60
    Unit* mUnit=nullptr;                                                       // +0x58
protected:
    void SetSpeedFlag(bool,float);
};

class CAiNavigatorLand : public CAiNavigatorImpl {
public:
    CAiNavigatorLand()=default;
    explicit CAiNavigatorLand(Unit& unit) : CAiNavigatorImpl(unit) {}
    int Execute() override { return Tick(); }
    void SetSpeedThroughGoal(bool) override;                                   // 0x6611b0
    SOCellPos GoalCell() const override { return mGoalCell; }                           // 0x660b50
    gpg::Vector3 CurrentGoal() const override;                                 // 0x660b60
    bool ReachedGoal() const override;                                        // 0x660ab0
    bool MakeIdle() override;                                                  // 0x660bb0
    bool CheckArrival() override;                                              // 0x661220
    bool SetGoal(const NavigationGoal&,bool) override;                         // 0x661080
    bool SetGoalXYZ(const gpg::Vector3&,bool) override;                         // 0x6610c0
    bool SetGoalXZ(const Vector2f&,bool) override;                             // 0x661100
    bool UpdateGoal(const gpg::Vector3&) override;                             // 0x661120
    void Track(Entity*) override;                                              // 0x661180
    int Tick();                                                               // 0x6612b0
    bool PrepareGoal(SCoordsVec2&,bool force,bool& changed) const;              // 0x660c20
    bool RequestGoal(SCoordsVec2,bool force);                                  // 0x660d60
    SOCellPos mGoalCell{-1,-1};                                               // +0x78
    ERuleBPUnitMovementType mMovement=RULEUMT_None;                             // +0x7c
};

class CAiNavigatorAir : public CAiNavigatorImpl {
public:
    CAiNavigatorAir()=default;
    explicit CAiNavigatorAir(Unit& unit) : CAiNavigatorImpl(unit) {}
    int Execute() override { return Tick(); }
    void SetSpeedThroughGoal(bool) override;                                   // 0x6620c0
    void SetMoving(bool) noexcept override;                                   // 0x661a20
    SOCellPos GoalCell() const override;                                               // 0x661a00
    gpg::Vector3 CurrentGoal() const override;                                 // 0x661990
    bool ReachedGoal() const override;                                        // 0x661860
    void Track(Entity*) override;                                              // 0x661a80
    bool CheckArrival() override;                                              // 0x662130
    void AbortMove(bool) override;                                             // 0x661f40
    bool SetGoal(const NavigationGoal&,bool) override;                         // 0x661ca0
    bool SetGoalXZ(const Vector2f&,bool) override;                             // 0x661d30
    bool SetGoalXYZ(const gpg::Vector3&,bool) override;                         // 0x661da0
    bool UpdateGoal(const gpg::Vector3&) override;                             // 0x661e80
    SOCellPos NearestGoalCell(const NavigationGoal&) const;                    // 0x661b30
    int Tick();                                                               // 0x6621f0
    void RefreshTarget();                                                      // 0x661eb0
    gpg::Vector3 mRequested{};                                               // +0x6c
    bool mUnknown84=false;                                                    // +0x84
};

class LuaFactory;
const LuaFactory& AiNavigatorMethods();
std::unique_ptr<IAiNavigator> CreateAiNavigatorLand(Unit&);                    // 0x662650
std::unique_ptr<IAiNavigator> CreateAiNavigatorAir(Unit&);                     // 0x6626a0
} // namespace Moho
