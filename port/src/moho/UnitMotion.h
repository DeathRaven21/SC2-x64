#pragma once
#include "SimulationEnums.h"
#include "UnitEconomy.h"
#include "ScopedWeakPtr.h"
#include "TransformReflect.h"
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include <limits>
#include <memory>

namespace Moho {
struct NavigationGoal;
struct SPhysBody;

struct FlightForces { gpg::Vector3 force,torque; };
struct FlightSteering {
    gpg::Vector3 motion{},up{},forward{};
};
struct SCommandTarget;
class CCommandTask;
class Entity;
class Unit;

enum class MotionState : int { None,Attached,Ballistic,Crashed };
enum class HorizontalMotion : int { Cruise,Stopped };
enum class TurnMotion : int { Straight,Turn,SharpTurn };
enum class VerticalMotion : int { Top,Bottom,Up,Down,Hover };

class CUnitMotion {
public:
    CUnitMotion() : mUnit(nullptr),mUnknown90(true),mSurfaceOffset(0) {}        // 0x7b21a0, archive shell
    explicit CUnitMotion(Unit& unit) : mUnit(&unit) {}
    static std::unique_ptr<CUnitMotion> Create(Unit&);                          // 0x7b2470
    int UpdateFromAgent();
    int Tick();                                                               // 0x7b4260
    void UpdateSurface(const gpg::Vector3&);                                   // 0x7b2c10
    void SetDestination(const gpg::Vector3&,const gpg::Vector3&,ELayer);        // 0x7b2e00
    void Warp(const VTransform&);                                              // 0x7b3a10
    void HoldPosition(const gpg::Vector3* point=nullptr);                      // 0x7b2ca0
    void FacePosition(const gpg::Vector3&);                                    // 0x7b2db0
    void SetHeading(gpg::Vector3);                                            // 0x7b2d20
    void ChangeLayer(ELayer);                                                  // 0x7b30f0
    void SetVerticalMotion(VerticalMotion);                                     // 0x7b37f0

    void SetMotionState(MotionState);                                          // 0x7b38c0
    void SetHorizontalMotion(HorizontalMotion);                                // 0x7b3780
    void SetMoving(bool);                                                      // 0x7bd6f0
    void SetTurnMotion(TurnMotion);                                            // 0x7b3830
    void Detach(Entity& parent,bool grounded,bool preserve);                    // 0x7b3b90
    void SetLaunch(const Quaternionf&,gpg::Vector3 velocity);                  // 0x7b3a90
    void Attach();                                                            // 0x7b3ad0
    void AdvanceJumpAltitude(VTransform&);                                    // 0x7be860
    void AdvanceJump(VTransform&);                                            // 0x7beaa0
    void UpdateBank(gpg::Vector3);
    void UpdateWobble();
    void AdvanceAir(VTransform&);                                             // 0x7b9440
    bool CheckGroundContact();                                                // 0x7b6670
    void PlanAttackRun(gpg::Vector3 forward,const SCommandTarget&,gpg::Vector3& desired); // 0x7b6f30
    float AttackAltitude(gpg::Vector3 offset,const SCommandTarget& target) const; // 0x7b6d70
    FlightForces AirForces(const SPhysBody&,gpg::Vector3 difference,gpg::Vector3 direction,
                           gpg::Vector3 forward,gpg::Vector3 arrival,
                           const SCommandTarget&);                             // 0x7b8900
    void CircleTarget(const SPhysBody&,FlightSteering&,gpg::Vector3& velocity,
                      const SCommandTarget&);                                  // 0x7b8060
    bool TransportHover() const;                                               // 0x7b6a30
    bool LandingMode() const;                                                  // 0x7b6ab0
    float FlightElevation() const;                                             // 0x7b6af0
    float FlightLift(float limit,float scale) const;                           // 0x7b6b40
    float FlightMoveGain(gpg::Vector3 velocity) const;                         // 0x7b6bf0
    void BankAircraft(const SPhysBody&,gpg::Vector3,FlightSteering&) const;    // 0x7b8720
    void SteerWinged(gpg::Vector3 forward,gpg::Vector3 difference,gpg::Vector3 direction,
                     gpg::Vector3 arrival,FlightSteering&,gpg::Vector3& velocity,float& turn) const; // 0x7b78f0
    bool AdvanceDive();                                                       // 0x7bded0
    void StartTumbling();
    bool SupportsCurrentLayer() const;                                        // 0x7b3e30, 0x7b2130
    void RecoilImpulse(gpg::Vector3);                                          // 0x7b3210
    void ApplyImpulse(gpg::Vector3,bool ballistic,float gravity);              // 0x7b3320
    float AdvanceBallistic(VTransform&,bool air);                             // 0x7bad60, 0x7bf110
    void AdvanceWater(VTransform&);                                           // 0x7be130
    void AdvanceHover(VTransform&);                                           // 0x7bd730
    void AdvanceLand(VTransform&);                                            // 0x7bde60
    void SubmitPose(VTransform&,float interval);                               // 0x7b3960
    gpg::Vector3 WaterNormal();                                               // 0x7bbfa0
    void ConformToWater(VTransform&);                                         // 0x7bcef0
    void UpdateTravelLayer();                                                 // 0x7be510
    void ConformToTerrain(VTransform&);                                       // 0x7bc260
    bool ApplyNavigation(VTransform&);                                        // 0x7bd120
    void AdvanceLayerTransition(VTransform&);                                 // 0x7bdd60

    Unit* mUnit;
    ELayer mTargetLayer=LAYER_None;                                           // +0x74
    VerticalMotion mVertical=VerticalMotion::Top;                             // +0x80
    bool mUnknown90=false;
    bool mUnknown8D=false,mUnknown8E=false;
    float mSurfaceOffset=std::numeric_limits<float>::infinity();             // +0x54
    gpg::Vector3 mDestination{},mDirection{};                                 // +0x18,+0x24
    float mSurface=0;                                                        // +0x4c
    bool mUnknown8C=false;
    int mLastIdleTick=0;                                                     // +0xac
    ScopedWeakPtr<Unit> mRaisedPlatform;                                      // +0x120
    float mVerticalOffset=0;                                                   // +0x48
    float mJumpHeight=0,mVerticalSpeed=0;                                      // +0x60,+0x64
    gpg::Vector3 mVelocity{};                                                 // +0x30
    gpg::Vector3 mGroundNormal{0,1,0};                                         // +0x0c
    float mGroundHeight=0;                                                    // +0x08
    gpg::Vector3 mRoll{},mNormalOffsetD8{};                         // +0xc0, +0xd8
    gpg::Vector3 mRollVelocity{},mDiveTilt{};                                 // +0xcc, +0x68
    float mDiveSpeed=0;                                                       // +0x58
    bool mTurningToTarget=false;                                              // +0x91
    float mTransitionTick=0;                                                  // +0x128
    VTransform mTransitionStart{{1,0,0,0},{}},mTransitionEnd{{1,0,0,0},{}};   // +0x12c, +0x148
    MotionState mState=MotionState::None;                                     // +0x78
    HorizontalMotion mHorizontal=HorizontalMotion::Stopped;                    // +0x7c
    TurnMotion mTurn=TurnMotion::Straight;                                     // +0x84
    gpg::Vector3 mWobbleVelocity{},mWobbleTarget{};                            // +0xe4, +0xf0
    gpg::Vector3 mAngularMomentum{};                                          // +0x108
    gpg::Vector3 mBallisticImpulse{};                                         // +0x1d8
    float mGravityOverride=std::numeric_limits<float>::max();                  // +0x1e4
    gpg::Vector3 mPreviousVelocity{};                                         // +0x3c
    float mFuelUseTime=0;                                                     // +0x04
    float mUnknown5C=std::numeric_limits<float>::infinity();                   // +0x5c
    float mCircleRadiusScale=1;                                               // +0x98
    float mRandomElevationOffset=0;                                           // +0x9c
    float mTargetAltitude=0;                                                  // +0x50
    int mFlightMode=0,mFlightTimer=0,mTurnTicks=0;                             // +0xa0, +0xa4, +0xa8
    gpg::Vector3 mPriorAirVelocity{};                                         // +0xb4
    gpg::Vector3 mAirForce{},mRequestedForce{};                               // +0xfc, +0x114
    bool mCircleReverse=false;                                                // +0x8f
    float mCircleElevation=0;                                                 // +0x94
    int mCarrierApproach=0;                                                   // +0x88, off, inbound or final
    int mUnknownB0=0;                                                        // +0xb0
    bool mUnknown92=false;                                                   // +0x92
    std::unique_ptr<CEconRequest> mRequest;                                   // +0x164
    SEconValue mEconomyValue;                                                 // +0x168
};

gpg::Vector3 MotionRotationVector(Quaternionf);                                // 0x7bbeb0
void RequestUnitAnimation(Unit&,const char* name,const char* detail=nullptr);  // 0x7a1550
bool MotionRotationValid(const Quaternionf&);                                  // 0x7b6520
void ReserveCommandArea(Unit&,gpg::Rect2i,bool);                               // 0x79eec0
void ReleaseCommandArea(Unit&);                                                // 0x79ef40
CCommandTask* ChangeLayerCommand(CCommandTask&,const NavigationGoal&);         // 0x6d6b00
CCommandTask* TeleportCommand(CCommandTask&,const SCommandTarget&);            // 0x6d6b20
} // namespace Moho
