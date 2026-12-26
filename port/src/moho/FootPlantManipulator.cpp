#include "FootPlantManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "DrawBounds.h"
#include "LuaVectorMath.h"
#include "Orientation.h"
#include "RaisedPlatform.h"
#include "STIMap.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitMotion.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace ani_fields;
using Foot=CFootPlantManipulator;

LuaMetatableFactory& FootMethods() {                                           // 0x1577d4c
    static LuaMetatableFactory factory{LuaSaveSlot::FootPlant};
    return factory;
}

template<class Archive> void FootFields(Archive* a,void* object,int,RRef*) {   // 0x711d30, 0x711e50
    auto& m=*static_cast<Foot*>(object);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    Value(*a,m.mFoot);
    Value(*a,m.mKnee);
    Value(*a,m.mHip);
    Value(*a,m.mAlternate);
    Value(*a,m.mStraightLegs);
    Value(*a,m.mMaxFootFall);
    Value(*a,m.mHalfHeight);
    Value(*a,m.mOrientFoot);
    Value(*a,m.mOrientFootAngleMax);
    Value(*a,m.mOrientFootBlendHeight);
}

float SegmentLength(Vector3 v) {
    return float(draw::Sqrt(v.z*v.z+v.y*v.y+v.x*v.x));
}
constexpr Vector3 jointAxis{0,0,-1};
} // namespace

void CFootPlantManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Foot> type("CFootPlantManipulator",".?AVCFootPlantManipulator@Moho@@",
        [](auto& t) { t.Defaults(); t.template Base<IAniManipulator>(); });
    static SerSaveLoadHelper<Foot> fields(FootFields<ReadArchive>,FootFields<WriteArchive>);
}
RType* CFootPlantManipulator::GetClass() const { return RTYPE_Of<Foot>(); }
RRef CFootPlantManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CFootPlantManipulator::CFootPlantManipulator(Unit& u,int foot,int knee,int hip,int alternate,
                                             bool straight,float maxFall,bool orient,
                                             float maxAngle,float blendHeight)
    : IAniManipulator(u.mActor ? *u.mActor : throw std::logic_error("foot plant needs an actor"),
                      u.mSim ? *u.mSim : throw std::logic_error("foot plant needs a simulation"),0),
      mUnit(&u),mFoot(foot),mKnee(knee),mHip(hip),mAlternate(alternate),
      mStraightLegs(straight),mMaxFootFall(maxFall),mOrientFoot(orient),
      mOrientFootAngleMax(maxAngle),mOrientFootBlendHeight(blendHeight) {
    if (mSim->mLua) Initialize(FootMethods().Get(mSim->mLua));
    AddBone(alternate==-1 ? foot : alternate);
    AddBone(knee);
    AddBone(hip);
    if (auto* pose=u.CurrentPose()) {
        auto* a=pose->Bone(hip);
        auto* b=pose->Bone(foot);
        if (a && b) {
            float y=a->World().position.y;
            mHalfHeight=std::fabs(b->World().position.y-y)*.5f;
        }
    }
}

Vector3 TerrainNormal(const STIMap& map,float x,float z) {
    float back=float(map.TerrainHeight(x,z-.5f));
    float left=float(map.TerrainHeight(x-.5f,z));
    float right=float(map.TerrainHeight(x+.5f,z));
    double front=map.TerrainHeight(x,z+.5f);
    Vector3 n{left-right,1,float(back-front)};
    draw::Normalize(n);
    return n;
}

void CFootPlantManipulator::Update() {
    auto* unit=mUnit.Get();
    if (!unit || unit->IsDead() || !unit->mSim || !unit->mSim->mMap ||
        !mController || !mController->mPose || mBones.size()<3) return;
    auto& pose=*mController->mPose;
    auto* foot=pose.Bone(mBones[0].index);
    auto* knee=pose.Bone(mBones[1].index);
    auto* hip=pose.Bone(mBones[2].index);
    if (!foot || !knee || !hip) return;
    const auto start=hip->World();
    auto middle=knee->World().position;
    const auto point=foot->World().position;
    auto forward=draw::RotationAxes(start.rotation).row[2];
    const auto& map=*unit->mSim->mMap;
    float ground=float(map.TerrainHeight(point.x,point.z));
    if (auto* motion=unit->mUnitMotion)
        if (auto* platform=motion->mRaisedPlatform.Get())
            ground+=RaisedPlatformHeight(platform,point);
    float y=point.y;
    if (mAlternate!=-1) {
        auto* original=pose.Bone(mFoot);
        if (!original) return;
        float base=original->World().position.y;
        if (!(base>y)) y=base;
    }
    float gap=std::max(0.f,y-ground);
    // The original compares ground + half height with ground itself.
    float target=std::min(ground+mHalfHeight,ground);
    if (y+mMaxFootFall>target) target=y+mMaxFootFall;
    float rise=(target-y)*.5f;

    // The x87 upper-joint subtraction rounds once, after both polynomials.
    // The second argument keeps the unrounded product on the x87 stack.
    float length=SegmentLength(middle-start.position);
    float reciprocal=1.f/length;
    float vertical=std::fabs(start.position.y-middle.y);
    float adjusted=std::min(length,vertical-rise);
    float angle=float(draw::ApproxAcos(double(adjusted)*reciprocal)-
                      draw::ApproxAcos(reciprocal*vertical));
    hip->Rotate(draw::AxisAngle(jointAxis,-angle));
    knee->Rotate(draw::AxisAngle(jointAxis,angle));

    middle=knee->World().position;
    auto delta=foot->World().position-middle;
    bool forwardBend=forward.z*delta.z+forward.x*delta.x+delta.y*0.f>0 && !mStraightLegs;
    length=SegmentLength(delta);
    reciprocal=1.f/length;
    vertical=std::fabs(delta.y);
    adjusted=std::min(length,vertical-rise);
    float before,after;
    if (forwardBend) {
        before=float(draw::ApproxAcos(reciprocal*vertical));
        after=float(draw::ApproxAcos(double(adjusted)*reciprocal));
    } else {
        before=float(draw::ApproxAsin(reciprocal*vertical));
        after=float(draw::ApproxAsin(reciprocal*adjusted));
    }
    knee->Rotate(draw::AxisAngle(jointAxis,-(after-before)));

    if (!mOrientFoot) return;
    float remaining=std::max(0.f,mOrientFootBlendHeight-gap);
    if (std::fabs(remaining)<1e-6f || std::fabs(mOrientFootBlendHeight)<1e-6f) return;
    float blend=remaining/mOrientFootBlendHeight;
    const auto q=foot->World().rotation;
    auto up=draw::RotateY(q);
    draw::Normalize(up);
    auto normal=TerrainNormal(map,point.x,point.z);
    constexpr float degree=.017453292f;
    float slope=float(draw::ApproxAcos(normal.z*up.z+normal.y*up.y+up.x*normal.x));
    float turn=std::min(slope,mOrientFootAngleMax*degree)*blend;
    if (!(turn>degree)) return;
    auto axis=draw::Inverse(q).Rotate(draw::Cross(up,normal));
    draw::Normalize(axis);
    foot->Rotate(draw::AxisAngle(axis,turn));
}

namespace {
int CreateFootPlantController(lua_State* L) {                                  // 0x711430
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    auto bone=[&](int i){ return LookupBone(*unit->mActor,LuaArgument(L,i)); };
    int foot=bone(2),knee=bone(3),hip=bone(4);
    int n=lua_gettop(L);
    // The embedded help omits the optional extra bone in slot five.
    int alternate=n>=5 ? bone(5) : -1;
    bool straight=n<6 || LuaArgument(L,6).ToBoolean();
    float fall=n>=7 ? LuaArgument(L,7).ToNumber() : 0;
    bool orient=n>=8 && LuaArgument(L,8).ToBoolean();
    float maxAngle=n>=9 ? LuaArgument(L,9).ToNumber() : 20;
    float blend=n>=10 ? LuaArgument(L,10).ToNumber() : 0;
    if (foot==-1 || knee==-1 || hip==-1) return 0;
    auto m=std::make_unique<Foot>(*unit,foot,knee,hip,alternate,straight,fall,orient,maxAngle,blend);
    if (!m->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    m.release();
    return 1;
}
} // namespace

const LuaBinding FootPlantLuaBindings::create{
    "CreateFootPlantController",
    "CreateFootPlantController(unit, footBone, kneeBone, hipBone, [straightLegs], [maxFootFall], [orientFoot], [orientFootAngleMax], [orientFootBlendHeight])",
    ani_lua::Invoke<CreateFootPlantController>
};

FootPlantLuaBindings::FootPlantLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.FootPlantManipulator",FootMethods(),"CFootPlantManipulator"),
      mBase(groups.sim,FootMethods(),AniManipulatorMethods(),"CFootPlantManipulator",
            "derived from IAniManipulator"),
      mCreate(groups.sim,create) {
    Foot::RegisterReflection();
}
} // namespace Moho
