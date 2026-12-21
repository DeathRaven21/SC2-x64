#include "EntityArchive.h"
#include "ArchiveFields.h"
#include "AniPose.h"
#include "EntityRecords.h"
#include "EntitySet.h"
#include "IntelHandleArchive.h"
#include "MathReflect.h"
#include "MotorArchive.h"
#include "PhysBodyArchive.h"
#include "SimArmyReflect.h"
#include "SimReflect.h"
#include "TextureScroller.h"
#include "Unit.h"
#include "gpg/RSharedPointerType.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void SaveArgs(WriteArchive* a,void* object,int,RRef*,SerSaveConstructResult* result) { // 0x762190
    RRef owner{};
    WriteSim(*a,static_cast<Entity*>(object)->mSim,&owner);
    result->mState=kTrackUnowned;
}
void Construct(ReadArchive* a,int,RRef*,SerConstructResult* result) {          // 0x762390
    Sim* sim=nullptr;
    RRef owner{};
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("Entity archive requires a simulation");
    result->SetUnowned(REF_MakeDynamic(new Entity(*sim,0x800)),0);
}

// The archived vector contains raw entity pointers. Runtime children use
// scoped weak links, whose intrusive next pointers never enter the archive.
void Attachments(ReadArchive& a,Entity& e) {
    std::vector<Entity*> children;
    Field(a,children);
    e.mAttachedEntities.clear();
    e.mAttachedEntities.reserve(children.size());
    for (auto* child:children) e.mAttachedEntities.emplace_back(child);
    SEntAttachInfo link;
    Field(a,link);
    e.mParent=link.mParent;
    e.mParentBone=link.mParentBone;
    e.mBone=link.mBone;
    e.mAttachOffset=link.mOffset;
}
void Attachments(WriteArchive& a,Entity& e) {
    std::vector<Entity*> children;
    children.reserve(e.mAttachedEntities.size());
    for (auto& link:e.mAttachedEntities) children.push_back(link.Get());
    Field(a,children);
    SEntAttachInfo link;
    link.mParent=e.mParent;
    link.mParentBone=e.mParentBone;
    link.mBone=e.mBone;
    link.mOffset=e.mAttachOffset;
    Field(a,link);
}

template<class Archive> void Transfer(Archive* a,void* object,int,RRef*) {    // 0x7689f0, 0x768f60
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    auto& e=*static_cast<Entity*>(object);
    if (!e.mSpatial) throw std::logic_error("Entity archive requires an active spatial state");
    auto& s=*e.mSpatial;
    Field(*a,e.mConstant);
    Field<CScriptObject>(*a,e);
    Field<CTask>(*a,e);
    Field(*a,e.mVariable);
    RRef army{},intel{},body{},motor{},pose{};
    if constexpr (reading) ReadSimArmy(*a,e.mArmy,&army);
    else WriteSimArmy(*a,e.mArmy,&army);
    Field(*a,e.mPendingCoords);
    TransferOwned(*a,s.history);                                             // 0x769830, 0x7684d0
    Value(*a,e.mPendingScale);
    Value(*a,e.mLastTick);
    TransferOwned(*a,s.collision);                                           // 0x76a490, 0x76a7f0
    Attachments(*a,e);
    Value(*a,e.mUnknown1A0);
    Value(*a,e.mUnknown1A1);
    Value(*a,e.mUnknown1A2);
    Field(*a,s.resource);
    if constexpr (reading) {
        ReadIntel(*a,s.restoredIntel,&intel);
        s.intel=s.restoredIntel.get();
    } else WriteIntel(*a,s.intel,&intel);
    EnumField<EVisibilityMode>(*a,e.mUnknown238);
    EnumField<EVisibilityMode>(*a,e.mUnknown23C);
    EnumField<EVisibilityMode>(*a,e.mUnknown240);
    EnumField<EVisibilityMode>(*a,e.mUnknown244);
    TransferOwned(*a,s.scroller);                                            // 0x76a030, 0x76abc0
    if constexpr (reading) e.mPreTick=s.scroller.get();
    auto* unit=e.AsUnit();
    auto& physics=unit ? unit->mBody : s.body;
    if constexpr (reading) ReadPhysBody(*a,physics,&body);
    else WritePhysBody(*a,physics,&body);
    Value(*a,e.mTrackWeaponStats);
    if constexpr (reading) {
        a->ReadString(&e.mStatsName);
        ReadMotor(*a,e.mMotion,&motor);
        SER_ReadShared(*a,s.pose,&pose);
    } else {
        a->WriteString(e.mStatsName);
        WriteMotor(*a,e.mMotion,&motor);
        SER_WriteShared(*a,s.pose,&pose);
    }
    Field(*a,s.bounds);
    Value(*a,e.mUnknown2B4);
    EnumField<ECollisionTestType>(*a,e.mUnknown1D8);
    if constexpr (reading) {
        if (s.collision) s.entry->Update(s.collision.get());
        if (s.pose) e.mSim->QueueEntityPose(e.mConstant.mEntity,s.pose);
    }
}
} // namespace

void ENTITY_RegisterArchive() {
    ENTITY_RegisterRecords();
    STI_RegisterEntityInfo();
    STI_RegisterEntityVariable();
    ARMY_RegisterSim();
    MATH_RegisterReflection();
    COLLISION_RegisterReflection();
    RegisterResourceId();
    INTEL_RegisterHandles();
    TEXTURE_RegisterScroller();
    PHYS_RegisterBody();
    MOTOR_RegisterReflection();
    ANIPOSE_RegisterReflection();
    static SerConstructHelper<Entity> ctor(Construct,[](void* p){ delete static_cast<Entity*>(p); });
    static SerSaveConstructHelper<Entity> args(SaveArgs);
    static SerSaveLoadHelper<Entity> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}
} // namespace Moho
