#include "AnimationManipulator.h"
#include "SimPrecision.h"
#include "AiReconDB.h"
#include "AnimBlueprint.h"
#include "AnimControl.h"
#include "AnimTexture.h"
#include "AnimTree.h"
#include "AniActor.h"
#include "AniPose.h"
#include "EntityScript.h"
#include "LuaFactory.h"
#include "ScaResource.h"
#include "Sim.h"
#include "SimArmy.h"
#include "STISound.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWarp.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
bool Match(EAnimEventDirection direction,bool reverse) {
    return direction==AED_Both || direction==(reverse?AED_Reverse:AED_Forward);
}

void Sound(Unit& unit,const std::string& name) {                             // 0x7a1370
    if (name.empty() || !unit.mSim) return;
    auto& sim=*unit.mSim;
    auto index=sim.mFocusArmy;
    if (index!=~0u && !VisibleToArmy(unit,index<sim.mArmies.size()?sim.mArmies[index]:nullptr)) return;
    STISoundRequest request(name.c_str());
    request.mKind=1;
    request.mPosition=unit.GetPosition();
    if (unit.mArmy) request.mArmy=unit.mArmy->mVariable.mFaction+1;
    if (unit.HasCategory("HERO") && index==(unit.mArmy?unsigned(unit.mArmy->mConstant.mIndex):~0u))
        request.mHero=true;
    AppendSoundRequest(sim.mSounds,request);
}
}

LuaMetatableFactory& AnimationManipulatorMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::Animation};
    return factory;
}

CAnimationManipulator::CAnimationManipulator(Unit& unit,CAniActor& actor,Sim& sim)
    : IAniManipulator(actor,sim,0),mUnit(&unit),mBoneMask(actor.mPose?actor.mPose->SourceCount():0,true),
      mRate(1),mFrame(-1) {
    Initialize(sim.mLua?AnimationManipulatorMethods().Get(sim.mLua):LuaObject{});
}

// This constructor takes an optional Lua state directly. The controller
// owns the link just as in the sim constructor, but no Sim is recorded.
CAnimationManipulator::CAnimationManipulator(Unit* unit,CAniActor& actor,lua_State* state)
    : IAniManipulator(actor,nullptr,0),mUnit(unit),mBoneMask(actor.mPose?actor.mPose->SourceCount():0,true),
      mRate(1),mFrame(-1) {
    Initialize(state?AnimationManipulatorMethods().Get(state):LuaObject{});
}

CAnimationManipulator::~CAnimationManipulator() {
    if (auto control=Current()) control->mFade.FadeTo(0,.2f);
}

std::shared_ptr<AnimControl> CAnimationManipulator::Current() const {
    std::shared_ptr<AnimControl> result;
    if (mControlId!=-1 && mController && mController->mPose)
        mController->mPose->FindControl(mControlId,result);
    return result;
}

void CAnimationManipulator::SetLooping(bool enabled) {
    mLooping=enabled;
    if (auto control=Current()) {
        if (!enabled) control->mMode=EAnimSampleMode::Clamp;
        else if (mRate>=0) control->mMode=EAnimSampleMode::LoopForward;
        else if (mRate<0) control->mMode=EAnimSampleMode::LoopReverse;
    }
}

void CAnimationManipulator::SetRate(float rate) {
    mRate=rate;
    if (auto control=Current()) control->mRate=rate;
    SignalFinished();
}

bool CAnimationManipulator::SignalFinished() {
    bool complete=!mAnimation || mRate==0 || (!mLooping &&
                  ((mRate<0 && mTime<=0) || (mRate>0 && mTime>=mAnimation->Header().duration)));
    Set(complete);
    return complete;
}

float CAnimationManipulator::MovementScale() const {
    auto* unit=mUnit.Get();
    if (!unit || !unit->GetUnitBlueprint()) return 0;
    auto v=unit->GetVelocity();
    float speed=float(draw::Sqrt(v.x*v.x+v.y*v.y+v.z*v.z));
    const float maxSpeed=unit->GetUnitBlueprint()->mPhysics.mMaxSpeed;
    float scale=SimPrecision::Single() ? (speed/maxSpeed)*10.f : float((double(speed)/maxSpeed)*10.);
    auto& state=unit->mVariable;
    if (std::memcmp(&state.mTransform28.rotation,&state.mTransform44.rotation,16))
        scale=scale>.25f?scale:.25f;
    return scale;
}

float CAnimationManipulator::Step(float scale) const {
    if (mPaused) return 0;
    float rate=mRate;
    if (mByDirection && mUnit.Get()) {
        auto v=mUnit.Get()->GetVelocity();
        auto q=mUnit.Get()->GetTransform().rotation;
        float x=(q.w*q.y+q.z*q.x)*2;
        float y=(q.z*q.y-q.w*q.x)*2;
        float z=1-(q.y*q.y+q.x*q.x)*2;
        if ((v.y*y+v.z*z)+v.x*x<0) rate=-rate;
    }
    return (mBySpeed?scale*rate:rate)*.1f;
}

void CAnimationManipulator::SetFraction(float fraction) {
    if (!mAnimation) return;
    if (mLooping) fraction-=std::floor(fraction);
    else fraction=std::max(0.f,std::min(1.f,fraction));
    mTime=mAnimation->Header().duration*fraction;
}

void CAnimationManipulator::SetTime(float time) {
    if (!mAnimation) return;
    auto duration=mAnimation->Header().duration;
    time=mLooping?(duration==0?0:FloatModulo(time,duration)):std::max(0.f,std::min(duration,time));
    if (std::fabs(mTime-time)<=.001f) return;
    mTime=time;
    float previous=time-Step(!mPaused && mBySpeed?MovementScale():0);
    if (auto control=Current()) {
        control->SetTime(time);
        control->mPreviousTime=previous;
        control->mUsePreviousTime=true;
    }
}

void CAnimationManipulator::Play(bool loop,bool bySpeed,const RAnimEventsBlueprint* events,
                                   const char* name,float blend,std::shared_ptr<RScaResource> sca) {
    int previous=mSerial;
    mSerial=int(unsigned(mSerial)+1);
    if (mAnimation && !mEnded) FireEnd(previous);
    if (!(blend>=0)) blend=.2f;
    if (auto control=Current()) {
        control->mFade.FadeTo(0,blend);
        mFading.push_back(mControlId);
    }
    if (sca) {
        if (!mController || !mController->mPose) throw std::logic_error("animation requires a pose");
        auto& pose=*mController->mPose;
        auto control=std::make_shared<AnimControl>(loop?EAnimSampleMode::Loop:EAnimSampleMode::Clamp,sca,pose.mMesh);
        control->mFade.FadeTo(1,blend);
        control->mUnknown69=bySpeed;
        pose.AddControl(control);
        mControlId=control->mId;
    } else {
        mControlId=-1;
        mBones.ResetStorage();
    }
    mAnimation=std::move(sca);
    mName=name?name:"";
    mEvents=events;
    mEnded=false;
    mNextEvent=events?0:-1;
    FireStart(mSerial);
    mTime=0;
    mFrame=-1;
    mNextEvent=0;
    mSerial=int(unsigned(mSerial)+1);
    if (mSerial==-1) mSerial=0;
    mLooping=loop;
    mBySpeed=bySpeed;
    SignalFinished();
}

void CAnimationManipulator::Update() {
    if (!mAnimation || !mAnimation->Header().frames) return;
    float scale=MovementScale();
    mTime+=Step(scale);
    float duration=mAnimation->Header().duration;
    if (!mLooping) mTime=std::max(0.f,std::min(duration,mTime));
    if (SignalFinished() && mFlagCC) return;
    if (auto control=Current()) {
        control->SetTime(mTime);
        mController->mPose->Invalidate();
    }
    for (auto it=mFading.begin();it!=mFading.end();) {
        std::shared_ptr<AnimControl> old;
        if (!mController || !mController->mPose || !mController->mPose->FindControl(*it,old)) {
            it=mFading.erase(it);
            continue;
        }
        old->SetTime(old->mTime+(old->mUnknown69?scale*old->mRate:old->mRate)*.1f);
        mController->mPose->Invalidate();
        ++it;
    }
    float frame=(float(mAnimation->Header().frames-1)/duration)*mTime;
    int serial=mSerial;
    FireTimed(mPreviousTime,mTime,mByDirection,serial);
    if (serial!=mSerial) return;
    mPreviousTime=mTime;
    mFrameChanged=frame!=mFrame;
    mFrame=frame;
    if (!mEnded && !mLooping && (mRate<0?mTime<=0:mTime>=duration)) FireEnd(serial);
}

void CAnimationManipulator::FireStart(int serial) {
    if (!mEvents) return;
    bool reverse=mRate<0;
    int start=mSerial;
    for (auto* event:mEvents->mOnStart) {
        if (Match(event->mDirection,reverse)) Fire(*event,serial);
        if (mSerial!=start) return;
    }
}

void CAnimationManipulator::FireEnd(int serial) {
    mEnded=true;
    bool reverse=mRate<0;
    int start=mSerial;
    if (mEvents) for (auto* event:mEvents->mOnEnd) {
        if (Match(event->mDirection,reverse)) Fire(*event,serial);
        if (mSerial!=start) return;
    }
    RAnimEventBlueprint end;
    end.mType=AECT_AnimStateEvent;
    end.mArgs.mStringArg1="AnimEnd";
    Fire(end,serial);
}

void CAnimationManipulator::FireTimed(float oldTime,float time,bool reverse,int serial) {
    if (!mEvents || unsigned(mNextEvent)>=mEvents->mTimed.size()) return;
    int initial=mNextEvent,start=mSerial;
    do {
        auto* event=mEvents->mTimed[mNextEvent];
        float t=event->mTime==-2?mAnimation->Header().duration:event->mTime;
        if (!Match(event->mDirection,reverse)) break;
        bool crossed=reverse ?
            (oldTime>t && t>=time) || (time>oldTime && (t>=time || oldTime>t)) :
            (t>oldTime && time>=t) || (oldTime>time && (time>=t || t>oldTime));
        if (!crossed) break;
        Fire(*event,serial);
        if (start!=mSerial) return;
        if (unsigned(++mNextEvent)>=mEvents->mTimed.size()) mNextEvent=0;
    } while (mNextEvent!=initial);
}

void CAnimationManipulator::Fire(const RAnimEventBlueprint& event,int serial) {
    auto* unit=mUnit.Get();
    if (!unit) return;
    auto& a=event.mArgs;
    switch (event.mType) {
    case AECT_PlayEffect:                                                      // 0x7a1500
        CallEntityMethod(*unit,"AnimEventPlayEffectCallback",a.mStringArg1.c_str(),a.mStringArg2.c_str(),a.mIntArg1);
        break;
    case AECT_PlaySound: Sound(*unit,a.mStringArg1); break;
    case AECT_AnimStateEvent:                                                  // 0x7a1310
        if (auto* tree=unit->mUnitAnimation)
            tree->Dispatch(a.mStringArg1.c_str(),serial,a.mStringArg2.c_str(),a.mIntArg1);
        break;
    case AECT_LuaCallback: {
        auto name=mName.empty() && mAnimation?mAnimation->mName:mName;
        CallEntityMethod(*unit,a.mStringArg1.c_str(),a.mStringArg2.c_str(),name.c_str());
        break;
    }
    case AECT_Offset: {
        auto pose=VTransform::Load(unit->GetTransform());
        pose.position.x+=a.mVectorArg1.x;
        pose.position.y+=a.mVectorArg1.y;
        pose.position.z+=a.mVectorArg1.z;
        WarpUnitToPose(*unit,pose);
        break;
    }
    }
}
} // namespace Moho
