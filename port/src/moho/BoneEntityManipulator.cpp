#include "BoneEntityManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "EntityLua.h"
#include "Sim.h"
#include "Unit.h"
#include <limits>

namespace Moho {
namespace {
using namespace gpg;
using namespace ani_fields;
using Attachment=CBoneEntityManipulator;

LuaMetatableFactory& AttachmentMethods() {                                     // 0x1577d3c
    static LuaMetatableFactory factory{LuaSaveSlot::Attachment};
    return factory;
}

template<class Archive> void Fields(Archive* a,void* object,int,RRef*) {       // 0x70cb80, 0x70cc80
    auto& m=*static_cast<Attachment*>(object);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    Field<WeakPtr<Entity>>(*a,m.mTarget);
    Value(*a,m.mTargetBone);
    Field(*a,m.mPivot);
}
} // namespace

void CBoneEntityManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Attachment> type("CBoneEntityManipulator",".?AVCBoneEntityManipulator@Moho@@",
        [](auto& t) { t.Defaults(); t.template Base<IAniManipulator>(); });
    static SerSaveLoadHelper<Attachment> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
RType* CBoneEntityManipulator::GetClass() const { return RTYPE_Of<Attachment>(); }
RRef CBoneEntityManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CBoneEntityManipulator::CBoneEntityManipulator(Unit& u,int bone,Entity* target,int targetBone,bool flag)
    : IAniManipulator(u.mActor ? *u.mActor : throw std::logic_error("bone attachment needs an actor"),
                      u.mSim ? *u.mSim : throw std::logic_error("bone attachment needs a simulation"),0),
      mUnit(&u),mTarget(target),mTargetBone(targetBone) {
    if (mSim->mLua) Initialize(AttachmentMethods().Get(mSim->mLua));
    AddBone(bone);
    CenterPivot();
    Update();
    if (flag && u.CurrentPose())
        if (auto* b=u.CurrentPose()->Bone(bone)) b->mFlags|=CAniPoseBone::Flag4; // 0x70cde0
}

void CBoneEntityManipulator::SetPivot(Vector3 p) {
    mPivot={LoadX87(p.x),LoadX87(p.y),LoadX87(p.z)};
}

void CBoneEntityManipulator::CenterPivot() {
    auto* pose=mController ? mController->mPose.get() : nullptr;
    auto* source=pose && !mBones.empty() ? pose->SourceBone(mBones[0].index) : nullptr;
    if (!source) return;
    const auto& box=source->bounds;
    mPivot={(box.low.x+box.high.x)*.5f,(box.low.y+box.high.y)*.5f,(box.high.z+box.low.z)*.5f};
}

void CBoneEntityManipulator::Update() {
    auto* pose=mController ? mController->mPose.get() : nullptr;
    auto* bone=pose && !mBones.empty() ? pose->Bone(mBones[0].index) : nullptr;
    if (!bone) return;
    auto* target=mTarget.Get();
    if (!target) {
        bone->SetTransform({{1,0,0,0},{0,-10000,0}});
        pose->mBoundingRadius=-std::numeric_limits<float>::infinity();         // 0x70cdd0
        return;
    }
    auto* unit=mUnit.Get();
    if (!unit) return;
    auto transform=target->WorldPose(mTargetBone);
    transform.position=transform.position-transform.rotation.Rotate(mPivot);
    auto d=unit->GetPosition()-transform.position;
    float distance=float(draw::Sqrt(d.z*d.z+d.y*d.y+d.x*d.x));
    if (distance>pose->mBoundingRadius) pose->mBoundingRadius=distance;         // 0x70cdb0
    bone->SetAbsolute();
    bone->SetTransform(transform);
}

namespace {
int SetPivot(lua_State* L) {                                                   // 0x70c080
    auto* m=ani_lua::Require<Attachment>(L);
    m->SetPivot({LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber(),LuaArgument(L,4).ToNumber()});
    lua_settop(L,1);
    return 1;
}

int Bone(Entity& e,LuaArgument arg,int minimum) {
    if (arg.IsNumber()) {
        int index=arg.ToInteger();
        // The numeric path queries the count but retains the original index.
        if (index>=minimum) (void)e.BoneCount();
        return index;
    }
    const char* name=arg.ToString();
    return name ? e.FindBone(name) : -1;
}

int AttachBone(lua_State* L) {                                                 // 0x70c290
    auto* unit=Unit::Require(L,1);
    int source=Bone(*unit,LuaArgument(L,2),0);
    auto* target=Entity::Require(L,3);
    int destination=Bone(*target,LuaArgument(L,4),-2);
    bool flag=LuaArgument(L,5).ToBoolean();
    auto* pose=unit->CurrentPose();
    if (!pose || !pose->Bone(source) || !unit->mSim) return 0;
    auto m=std::make_unique<Attachment>(*unit,source,target,destination,flag);
    if (!m->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    m.release();
    return 1;
}
} // namespace

const LuaBinding BoneEntityLuaBindings::pivot{
    "SetPivot","manip:SetPivot(x,y,z) -- Set the pivot point of the attached bone",ani_lua::Invoke<SetPivot>
};
const LuaBinding BoneEntityLuaBindings::attach{
    "AttachBoneToEntityBone","Attach a unit bone position to an entity bone position",ani_lua::Invoke<AttachBone>
};

BoneEntityLuaBindings::BoneEntityLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.BoneEntityManipulator",AttachmentMethods(),"CBoneEntityManipulator"),
      mBase(groups.sim,AttachmentMethods(),AniManipulatorMethods(),"CBoneEntityManipulator",
            "derived from IAniManipulator"),
      mPivot(groups.sim,pivot,"CBoneEntityManipulator",&AttachmentMethods()),
      mAttach(groups.sim,attach,"Entity",&EntityMethods()) {
    Attachment::RegisterReflection();
}
} // namespace Moho
