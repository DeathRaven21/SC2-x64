#pragma once
#include "AniBinding.h"
#include "ScriptEvent.h"
#include "ScopedWeakPtr.h"
#include "gpg/Geometry.h"
#include "gpg/fastvector.h"

namespace Moho {
class CAniActor;
class CAniPoseBone;
class Sim;
class Unit;

// The unit owns its actor. Destroying a manipulator removes it from the actor
// before the actor releases any remaining manipulators during teardown.
class IAniManipulator : public CScriptEvent {
public:
    using Bone=SAniManipBinding;
    struct Link : gpg::DListNode {
        IAniManipulator* owner;
        explicit Link(IAniManipulator* p) : owner(p) {}
        ~Link() { Unlink(); }
    };
    static LuaObject Prototype(lua_State*);
    IAniManipulator()=default;                                                // 0x713170
    IAniManipulator(CAniActor&,Sim&,int priority);                            // 0x7131e0
    IAniManipulator(CAniActor&,Sim*,int priority);
    ~IAniManipulator() override=default;                                      // 0x706a90
    virtual void Update()=0;
    virtual bool Last() const { return false; }                               // 0x706b30
    gpg::RType* GetClass() const override;                                    // 0x706a50
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x706a70
    int AddBone(int index);                                                   // 0x713270
    void SetPriority(int);                                                    // 0x7132f0

    Link mLink{this};                                                         // +0x44
    int mPriority=0;
    gpg::fastvector_n<Bone,2> mBones;
    CAniActor* mController=nullptr;
    Sim* mSim=nullptr;
    bool mEnabled=false;
};

class CBuilderArmManipulator : public IAniManipulator {
public:
    static CBuilderArmManipulator* FromWeakHead(WeakLink** head) {
        return static_cast<CBuilderArmManipulator*>(CScriptObject::FromWeakHead(head));
    }
    static LuaObject Prototype(lua_State*);
    CBuilderArmManipulator()=default;                                         // 0x70d0c0
    CBuilderArmManipulator(Unit&,Sim&,int yaw,int pitch,int aim);             // 0x70d1b0
    ~CBuilderArmManipulator() override=default;                               // 0x70d160
    gpg::RType* GetClass() const override;                                    // 0x70ce20
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x70ce40
    void SetAngles(float yaw,float pitch) { mYaw=yaw; mPitch=pitch; }         // 0x70ce80
    void SetLimits(float yawMin,float yawMax,float yawStep,
                   float pitchMin,float pitchMax,float pitchStep);            // 0x70d8f0
    void Update() override;                                                    // 0x70d9f0
    gpg::Vector3 AimDirection(gpg::Vector3 target) const;                     // 0x70db50
    bool Track(const gpg::Vector3& direction,unsigned flags,bool slow);        // 0x70d4b0

    ScopedWeakPtr<Unit> mUnit;
    float mYaw=0,mPitch=0;
    int mAimBone=-1;
    bool mTracking=false;
    float mYawCenter=0,mYawRange=3.1415927f,mYawStep=.062831856f;
    float mPitchCenter=15,mPitchRange=30,mPitchStep=.061086524f;
    bool mReady=false;
private:
    unsigned Turn(CAniPoseBone&,gpg::Vector3,float center,float range,float step,unsigned flags);
};

void BUILDERARM_RegisterTypes();
} // namespace Moho
