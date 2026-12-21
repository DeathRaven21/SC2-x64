#include "CommandPatrol.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandMoveReflect.h"
#include "CoordsReflect.h"
#include "DrawBox.h"
#include "RWeakPtrType.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;
using Patrol=CUnitPatrolTask;

template<class Event>
void AddListener(BlueprintType<Patrol>& t,Patrol& patrol) {
    auto* listener=static_cast<Listener<Event>*>(&patrol);
    auto* type=RTYPE_Of<Listener<Event>>();
    int offset=int(std::uintptr_t(listener)-std::uintptr_t(&patrol));
    t.AddBase({type->GetName(),type,offset});
}

void Describe(BlueprintType<Patrol>& t) {                                    // 0x6eca30
    // This task is allocated by the archive constructor. It does not
    // install NewRef, placement constructors or a placement destructor.
    t.Base<CCommandTask>();
    Patrol sample;
    AddListener<ECommandEvent>(t,sample);
    AddListener<EAiNavigatorEvent>(t,sample);
}

void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {            // 0x6ecbc0, 0x6ecbd0
    result->SetUnowned(REF_MakeDynamic(new Patrol),0);
}
void Destroy(void* p) { delete static_cast<Patrol*>(p); }                    // 0x6eebd0

void Load(ReadArchive* archive,void* p,int,RRef*) {                           // 0x6ecc60, 0x6eef60
    auto& task=*static_cast<Patrol*>(p);
    RRef owner{};
    archive->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    ReadCommandTaskPointer(*archive,task.mParent,&owner);
    task.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(archive,&owner);
    archive->Read(RTYPE_Of<NavigationGoal>(),&task.mGoal,&owner);
    archive->ReadFloat(&task.mDistanceSquared);
    archive->ReadBool(&task.mNavigating);
    archive->ReadBool(&task.mDone);
    archive->ReadBool(&task.mAggressive);
    archive->Read(RTYPE_Of<draw::Box3f>(),&task.mBox,&owner);
    archive->ReadUInt(&task.mTicks);
    archive->Read(RTYPE_Of<EntitySet>(),&task.mReclaimed,&owner);
}

void Save(WriteArchive* archive,void* p,int,RRef*) {                          // 0x6ecc70, 0x6ef0b0
    auto& task=*static_cast<Patrol*>(p);
    RRef owner{};
    archive->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    WriteCommandTaskPointer(*archive,task.mParent,&owner);
    RWeakPtrType<CUnitCommand>::WriteTarget(archive,task.mCommand,&owner);
    archive->Write(RTYPE_Of<NavigationGoal>(),&task.mGoal,&owner);
    archive->WriteFloat(LoadX87(task.mDistanceSquared));
    archive->WriteBool(task.mNavigating);
    archive->WriteBool(task.mDone);
    archive->WriteBool(task.mAggressive);
    archive->Write(RTYPE_Of<draw::Box3f>(),&task.mBox,&owner);
    archive->WriteUInt(task.mTicks);
    archive->Write(RTYPE_Of<EntitySet>(),&task.mReclaimed,&owner);
}
} // namespace

void COMMAND_RegisterPatrolTask() {
    COMMAND_RegisterBuildTasks();
    CUnitCommand::RegisterReflection();
    NAVIGATOR_RegisterEvents();
    COORDS_RegisterReflection();
    BOX_RegisterReflection();
    ENTITYSET_RegisterReflection();
    static BlueprintType<Patrol> type("CUnitPatrolTask",".?AVCUnitPatrolTask@Moho@@",Describe);
    static SerConstructHelper<Patrol> constructor(Construct,Destroy);
    static SerSaveLoadHelper<Patrol> fields(Load,Save);
}
} // namespace Moho
