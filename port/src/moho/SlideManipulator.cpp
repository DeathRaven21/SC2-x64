#include "SlideManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "BoundsTree.h"
#include "Sim.h"
#include "Unit.h"
#include <algorithm>

namespace Moho {
namespace {
using Slider=CSlideManipulator;
LuaMetatableFactory& SlideMethods() {                                          // 0x1577d6c
    static LuaMetatableFactory factory{LuaSaveSlot::Slide};
    return factory;
}

template<class Archive> void Fields(Archive* ar,void* object,int,gpg::RRef*) { // 0x725ab0, 0x725bb0
    using namespace ani_fields;
    auto& m=*static_cast<Slider*>(object);
    Field(*ar,static_cast<IAniManipulator&>(m));
    Field(*ar,m.mCurrent);
    Field(*ar,m.mGoal);
    Value(*ar,m.mMaxSpeed);
    Value(*ar,m.mSpeed);
    Value(*ar,m.mAcceleration);
    Value(*ar,m.mDeceleration);
    Value(*ar,m.mWorldUnits);
}
} // namespace

void CSlideManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Slider> type("CSlideManipulator",".?AVCSlideManipulator@Moho@@",[](auto& t) {
        t.Defaults();
        t.template Base<IAniManipulator>();
    });
    static gpg::SerSaveLoadHelper<Slider> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
gpg::RType* CSlideManipulator::GetClass() const { return gpg::RTYPE_Of<Slider>(); }
gpg::RRef CSlideManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CSlideManipulator::CSlideManipulator(CAniActor& actor,Sim& sim,int bone)
    : IAniManipulator(actor,sim,0) {
    Initialize(sim.mLua ? SlideMethods().Get(sim.mLua):LuaObject{});
    AddBone(bone);
    Set(true);
}

void CSlideManipulator::SetGoal(gpg::Vector3 goal) {
    mGoal=goal;
    if (!mWorldUnits && mController && mController->mPose) mGoal*=mController->mPose->mScale;
    // 0x724589 compares the caller's unscaled vector against current translation.
    Set(!draw::CompareVectorBytes(goal,mCurrent));
}

void CSlideManipulator::SetSpeed(float speed) {
    if (speed>0) {
        mMaxSpeed=speed*.1f;
        if (!mWorldUnits && mController && mController->mPose) mMaxSpeed*=mController->mPose->mScale;
    } else {
        mMaxSpeed=-1;
        mSpeed=0;
    }
}

void CSlideManipulator::SetAcceleration(float v) { mAcceleration=std::max(0.f,v)*.1f; }
void CSlideManipulator::SetDeceleration(float v) { mDeceleration=std::max(0.f,v)*.1f; }

bool CSlideManipulator::ShouldDecelerate() const {
    const auto delta=mGoal-mCurrent;
    float distance=float(draw::Sqrt(delta.x*delta.x+delta.z*delta.z+delta.y*delta.y));
    float speed=mSpeed*10.f,decel=mDeceleration*10.f;
    float stoppingDistance=decel>0 ? speed*speed/(2.f*decel):0.f;
    return stoppingDistance>distance;
}

void CSlideManipulator::Update() {
    if (mBones.empty() || !(mBones[0].flags&0x8000)) return;
    if (mMaxSpeed>0) {
        if (mDeceleration>0 && ShouldDecelerate()) mSpeed-=mDeceleration*.1f;
        else if (mAcceleration>0) mSpeed+=mAcceleration*.1f;
        else mSpeed=mMaxSpeed;
        mSpeed=std::max(0.f,std::min(mMaxSpeed,mSpeed));
    }
    auto delta=mGoal-mCurrent;
    if (mMaxSpeed>0 && draw::LimitMagnitude(delta,mSpeed)) {
        mCurrent=mCurrent+delta;
        Set(false);
    } else {
        mSpeed=0;
        mCurrent=mGoal;
        Set(true);
    }
    if (!mController || !mController->mPose) return;
    if (auto* bone=mController->mPose->Bone(mBones[0].index)) {
        bone->Translate(mCurrent);
        if (mMaxSpeed<0) bone->mFlags|=CAniPoseBone::Flag4;
    }
}

namespace {
using ani_lua::Invoke;
gpg::Vector3 Point(lua_State* L,int i) {
    return {LuaArgument(L,i).ToNumber(),LuaArgument(L,i+1).ToNumber(),LuaArgument(L,i+2).ToNumber()};
}

int Create(lua_State* L) {                                                    // 0x7246c0
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    int bone=LookupBone(*unit->mActor,LuaArgument(L,2));
    auto p=std::make_unique<Slider>(*unit->mActor,*unit->mSim,bone);
    if (lua_gettop(L)>=7) p->mWorldUnits=LuaArgument(L,7).ToBoolean();
    if (lua_gettop(L)>=3) p->SetGoal(Point(L,3));
    if (lua_gettop(L)>=6) p->SetSpeed(LuaArgument(L,6).ToNumber());
    if (!p->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    p.release();
    return 1;
}

int WorldUnits(lua_State* L) {                                                // 0x724a00
    ani_lua::Require<Slider>(L)->mWorldUnits=LuaArgument(L,2).ToBoolean();
    lua_settop(L,1);
    return 1;
}

int SetSpeed(lua_State* L) {                                                  // 0x724b70
    if (auto* p=ani_lua::Require<Slider>(L,true)) {
        p->SetSpeed(LuaArgument(L,2).ToNumber());
        lua_settop(L,1);
    } else lua_pushnil(L);
    return 1;
}

template<bool decel> int Acceleration(lua_State* L) {                         // 0x724d60, 0x724f10
    auto& p=*ani_lua::Require<Slider>(L);
    float value=LuaArgument(L,2).ToNumber();
    if (decel) p.SetDeceleration(value);
    else p.SetAcceleration(value);
    lua_settop(L,1);
    return 1;
}

int Goal(lua_State* L) {                                                      // 0x7250c0
    ani_lua::Require<Slider>(L)->SetGoal(Point(L,2));
    lua_settop(L,1);
    return 1;
}

int Destroyed(lua_State* L) {                                                 // 0x7252d0
    lua_pushboolean(L,!ani_lua::Require<Slider>(L,true));
    return 1;
}

const LuaBinding entries[]{
    {"CreateSlider","CreateSlider(unit, bone, [goal_x, goal_y, goal_z, [speed, [world_space]]])",Invoke<Create>},
    {"SetWorldUnits","CSlideManipulator:SetWorldUnits(bool)",Invoke<WorldUnits>},
    {"SetSpeed","CSlideManipulator:SetSpeed(speed)",Invoke<SetSpeed>},
    {"SetAcceleration","CSlideManipulator:SetAcceleration(acc)",Invoke<Acceleration<false>>},
    {"SetDeceleration","CSlideManipulator:SetDeceleration(dec)",Invoke<Acceleration<true>>},
    {"SetGoal","CSlideManipulator:SetGoal(goal_x, goal_y, goal_z)",Invoke<Goal>},
    {"BeenDestroyed","CSlideManipulator:BeenDestroyed()",Invoke<Destroyed>}
};
} // namespace

SlideLuaBindings::SlideLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.SlideManipulator",SlideMethods(),"CSlideManipulator"),
      mBase(groups.sim,SlideMethods(),AniManipulatorMethods(),"CSlideManipulator",
            "derived from IAniManipulator") {
    Slider::RegisterReflection();
    mMethods[0]=std::make_unique<CScrLuaBinder>(groups.sim,entries[0]);
    for (unsigned i=1;i<mMethods.size();++i)
        mMethods[i]=std::make_unique<CScrLuaBinder>(groups.sim,entries[i],"CSlideManipulator",&SlideMethods());
}
} // namespace Moho
