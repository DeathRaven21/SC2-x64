#pragma once
#include "BuilderArm.h"
#include <memory>
#include <string>
#include <vector>

namespace Moho {
class AnimControl;
class RAnimEventBlueprint;
class RAnimEventsBlueprint;
class RScaResource;
class LuaMetatableFactory;
void ANIMATOR_RegisterArchive();
LuaMetatableFactory& AnimationManipulatorMethods();                            // 0x1577d54

class CAnimationManipulator final : public IAniManipulator {
public:
    static CAnimationManipulator* FromWeakHead(WeakLink** head) {
        return static_cast<CAnimationManipulator*>(CScriptObject::FromWeakHead(head));
    }
    gpg::RType* GetClass() const override;                                    // 0x7169e0
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x716a00
    CAnimationManipulator()=default;                                         // 0x716e80
    CAnimationManipulator(Unit&,CAniActor&,Sim&);                            // 0x716fa0
    CAnimationManipulator(Unit*,CAniActor&,lua_State*);                      // 0x7171a0
    void SetBoneEnabled(int index,bool enabled) { mBoneMask[index]=enabled; } // 0x716a20
    ~CAnimationManipulator() override;                                       // 0x717480
    bool Last() const override { return true; }                              // 0x716ab0
    void Update() override;                                                  // 0x718020
    void SetFraction(float fraction);                                         // 0x717650
    void SetTime(float time);                                                // 0x717700
    bool SignalFinished();                                                    // 0x717a80
    void Play(bool loop,bool bySpeed,const RAnimEventsBlueprint*,const char* name,
              float blend,std::shared_ptr<RScaResource>);                      // 0x717b00
    void SetLooping(bool enabled);                                           // 0x717e60
    void SetRate(float rate);                                                // 0x717f50
    void FireStart(int serial);                                              // 0x718520
    void FireTimed(float oldTime,float time,bool reverse,int serial);         // 0x7185a0
    void FireEnd(int serial);                                                // 0x7186e0
    void Fire(const RAnimEventBlueprint&,int serial);                         // 0x718860

    ScopedWeakPtr<Unit> mUnit;                                                // +0x80
    std::vector<bool> mBoneMask;
    std::shared_ptr<RScaResource> mAnimation;                                 // +0x9c
    std::vector<int> mFading;
    int mControlId=-1;
    float mRate=0,mTime=0,mFrame=0,mPreviousTime=0;
    bool mLooping=false,mFrameChanged=false,mPaused=false,mFlagCB=false;
    bool mFlagCC=false,mByDirection=false,mBySpeed=false,mEnded=false;
    const RAnimEventsBlueprint* mEvents=nullptr;                             // +0xd0, borrowed from the raw animation
    int mNextEvent=-1,mSerial=-1;
    std::string mName;
private:
    std::shared_ptr<AnimControl> Current() const;
    float MovementScale() const;
    float Step(float scale) const;
};
} // namespace Moho
