#include "CommandMoveReflect.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandMove.h"
#include "RWeakPtrType.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

template<class Event,class Task>
void AddListener(BlueprintType<Task>& t,Task& sample) {
    auto* listener=static_cast<Listener<Event>*>(&sample);
    auto* type=RTYPE_Of<Listener<Event>>();
    int offset=int(std::uintptr_t(listener)-std::uintptr_t(&sample));
    t.AddBase({type->GetName(),type,offset});
}

template<class Task>
void Describe(BlueprintType<Task>& t) {                                        // 0x6eae40, 0x6eb710
    t.Defaults();
    t.template Base<CCommandTask>();
    Task sample;
    AddListener<EAiNavigatorEvent>(t,sample);
    AddListener<EFormationdStatus>(t,sample);
    AddListener<ECommandEvent>(t,sample);
}

void LoadMove(ReadArchive* a,void* p,int,RRef*) {                              // 0x6eaf60, 0x6ec5e0
    auto& m=*static_cast<CUnitMoveTask*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&m),&owner);
    ReadCommandTaskPointer(*a,m.mParent,&owner);
    a->Read(RTYPE_Of<Vector2f>(),&m.mGoal,&owner);
    a->Read(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&m.mCommand),&owner);
    a->ReadBool(&m.mAbort);
    a->ReadBool(&m.mTransport);
    a->ReadBool(&m.mReserved);
    a->ReadBool(&m.mDone);
    a->ReadBool(&m.mFixed);
    a->ReadBool(&m.mAdjust);
    a->ReadFloat(&m.mRadiusSquared);
}

void SaveMove(WriteArchive* a,void* p,int,RRef*) {                             // 0x6eaf70, 0x6ec700
    auto& m=*static_cast<CUnitMoveTask*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&m),&owner);
    WriteCommandTaskPointer(*a,m.mParent,&owner);
    a->Write(RTYPE_Of<Vector2f>(),&m.mGoal,&owner);
    a->Write(RTYPE_Of<WeakPtr<CUnitCommand>>(),static_cast<WeakPtr<CUnitCommand>*>(&m.mCommand),&owner);
    a->WriteBool(m.mAbort);
    a->WriteBool(m.mTransport);
    a->WriteBool(m.mReserved);
    a->WriteBool(m.mDone);
    a->WriteBool(m.mFixed);
    a->WriteBool(m.mAdjust);
    a->WriteFloat(LoadX87(m.mRadiusSquared));
}

void LoadForm(ReadArchive* a,void* p,int,RRef*) {                              // 0x6eb830, 0x6ec850
    auto& m=*static_cast<CUnitFormAndMoveTask*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&m),&owner);
    a->ReadBool(&m.mDone);
    a->Read(RTYPE_Of<Vector2f>(),&m.mGoal,&owner);
    m.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&owner);
}

void SaveForm(WriteArchive* a,void* p,int,RRef*) {                             // 0x6eb840, 0x6ec8f0
    auto& m=*static_cast<CUnitFormAndMoveTask*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&m),&owner);
    a->WriteBool(m.mDone);
    a->Write(RTYPE_Of<Vector2f>(),&m.mGoal,&owner);
    RWeakPtrType<CUnitCommand>::WriteTarget(a,m.mCommand,&owner);
}
} // namespace

void NAVIGATOR_RegisterEvents() {
    NAVIGATOR_RegisterEnums();
    RegisterBroadcaster<EAiNavigatorEvent>(".?AV?$Broadcaster@W4EAiNavigatorEvent@Moho@@@Moho@@",
                                           ".?AV?$Listener@W4EAiNavigatorEvent@Moho@@@Moho@@");
}

void COMMAND_RegisterMoveTasks() {
    COMMAND_RegisterBuildTasks();
    MATH_RegisterReflection();
    CUnitCommand::RegisterReflection();
    NAVIGATOR_RegisterEvents();
    FORMATION_RegisterReflection();
    static BlueprintType<CUnitMoveTask> move("CUnitMoveTask",".?AVCUnitMoveTask@Moho@@",Describe);
    static BlueprintType<CUnitFormAndMoveTask> form("CUnitFormAndMoveTask",
                                                    ".?AVCUnitFormAndMoveTask@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitMoveTask> moveFields(LoadMove,SaveMove);
    static SerSaveLoadHelper<CUnitFormAndMoveTask> formFields(LoadForm,SaveForm);
}
} // namespace Moho
