#include "SlaveManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "Camera.h"
#include "DrawBounds.h"
#include "RotationMath.h"
#include "Sim.h"
#include "Unit.h"

namespace Moho {
namespace {
using Slave=CSlaveManipulator;
LuaMetatableFactory& SlaveMethods() {                                          // 0x1577d64
    static LuaMetatableFactory factory{LuaSaveSlot::Slave};
    return factory;
}

template<class Archive> void Fields(Archive* a,void* p,int,gpg::RRef*) {       // 0x723a40, 0x723ae0
    using namespace ani_fields;
    auto& m=*static_cast<Slave*>(p);
    Field<IAniManipulator>(*a,m);
    Value(*a,m.mSource);
    Field(*a,m.mCurrent);
    Value(*a,m.mMaxRate);
}
} // namespace

void CSlaveManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<Slave> type("CSlaveManipulator",".?AVCSlaveManipulator@Moho@@",[](auto& t) {
        t.Defaults();
        t.template Base<IAniManipulator>();
    });
    static gpg::SerSaveLoadHelper<Slave> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
gpg::RType* CSlaveManipulator::GetClass() const { return gpg::RTYPE_Of<Slave>(); }
gpg::RRef CSlaveManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CSlaveManipulator::CSlaveManipulator(CAniActor& actor,Sim& sim,int destination,int source)
    : IAniManipulator(actor,sim,0),mSource(source),mMaxRate(-1.f) {
    Initialize(sim.mLua ? SlaveMethods().Get(sim.mLua):LuaObject{});
    AddBone(destination);
}

gpg::Matrix3 CSlaveManipulator::RelativeAxes(const gpg::Matrix3& bind,const gpg::Matrix3& source) {
    // Project each source axis into the bind frame. The original uses
    // a different order of additions for the second and third components.
    auto& x=bind.row[0];
    auto& y=bind.row[1];
    auto& z=bind.row[2];
    gpg::Matrix3 result;
    for (int i=0;i<3;++i) {
        auto& v=source.row[i];
        result.row[i]={v.x*x.x+v.y*x.y+v.z*x.z,
                       v.y*y.y+v.z*y.z+v.x*y.x,
                       v.y*z.y+v.z*z.z+v.x*z.x};
    }
    return result;
}

void CSlaveManipulator::Update() {
    if (mBones.empty() || !(mBones[0].flags&0x8000) || !mController ||
        !mController->mPrevious || !mController->mPose) return;
    auto* source=mController->mPrevious->Bone(mSource);
    auto* dest=mController->mPose->Bone(mBones[0].index);
    auto* bind=source ? source->Source():nullptr;
    if (!bind || !dest) return;
    auto axes=RelativeAxes(draw::RotationAxes(bind->local.rotation),
                           draw::RotationAxes(source->mLocal.rotation));
    auto goal=draw::RotationFromAxes(axes);
    bool reached=true;
    if (mMaxRate>=0) mCurrent=draw::StepRotation(mCurrent,goal,mMaxRate,reached);
    else mCurrent=goal;
    dest->Rotate(mCurrent);
    Set(reached);
}

namespace {
int Create(lua_State* L) {                                                    // 0x723140
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    auto& actor=*unit->mActor;
    int destination=LookupBone(actor,LuaArgument(L,2));
    int source=LookupBone(actor,LuaArgument(L,3));
    auto m=std::make_unique<Slave>(actor,*unit->mSim,destination,source);
    if (!m->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    m.release();
    return 1;
}
int SetMaxRate(lua_State* L) {                                                // 0x723300
    ani_lua::Require<Slave>(L)->mMaxRate=LuaArgument(L,2).ToNumber()*.00174532924f;
    lua_settop(L,1);
    return 1;
}
const LuaBinding create{"CreateSlaver","manip = CreateSlaver(unit, dest_bone, src_bone)\n"
    "Create a manipulator which copies the motion of src_bone onto dst_bone."
    "Priority matters! Only manipulators which come before the slave manipulator will be copied.",
    ani_lua::Invoke<Create>};
const LuaBinding rate{"SetMaxRate","SlaveManipulator:SetMaxRate(self, degrees_per_second)",
                       ani_lua::Invoke<SetMaxRate>};
} // namespace

SlaveLuaBindings::SlaveLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.SlaveManipulator",SlaveMethods(),"CSlaveManipulator"),
      mBase(groups.sim,SlaveMethods(),AniManipulatorMethods(),"CSlaveManipulator",
            "derived from IAniManipulator"),
      mCreate(groups.sim,create),mRate(groups.sim,rate,"CSlaveManipulator",&SlaveMethods()) {
    Slave::RegisterReflection();
}
} // namespace Moho
