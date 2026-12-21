#include "CommandTransportReflect.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "CommandCallAirStaging.h"
#include "CommandCallTeleport.h"
#include "CommandCallTransport.h"
#include "CommandCallLandTransport.h"
#include "CommandAssistMove.h"
#include "CommandBuild.h"
#include "CommandCargoReflect.h"
#include "CommandTargetReflect.h"
#include "CommandTeleport.h"
#include "CoordsReflect.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "gpg/Archive.h"
#include <type_traits>

namespace Moho {
namespace {
using namespace gpg;

template<class T> void Describe(BlueprintType<T>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
}

void LoadAssist(ReadArchive* a,void* p,int,RRef*) {                           // 0x6ba880, 0x6bbc40
    auto& t=*static_cast<CUnitAssistMoveTask*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    ReadCommandTaskPointer(*a,t.mParent,&owner);
    a->Read(RTYPE_Of<NavigationGoal>(),&t.mGoal,&owner);
    a->Read(RTYPE_Of<Vector3>(),&t.mCenter,&owner);
    a->ReadBool(&t.mPathPending);
}
void SaveAssist(WriteArchive* a,void* p,int,RRef*) {                          // 0x6ba890, 0x6bbd10
    auto& t=*static_cast<CUnitAssistMoveTask*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    WriteCommandTaskPointer(*a,t.mParent,&owner);
    a->Write(RTYPE_Of<NavigationGoal>(),&t.mGoal,&owner);
    a->Write(RTYPE_Of<Vector3>(),&t.mCenter,&owner);
    a->WriteBool(t.mPathPending);
}

// 0x6ce660 / 0x6ce770, 0x6ce890 / 0x6ce9a0. Both archive the boarded
// flag before the timer. In the land task this reverses the field order.
template<class Archive,class Task> void Pickup(Archive* a,void* p,int,RRef*) {
    using namespace ani_fields;
    auto& t=*static_cast<Task*>(p);
    Field<CCommandTask>(*a,t);
    Field<WeakPtr<Unit>>(*a,t.mCarrier);
    Value(*a,t.mBoarded);
    Value(*a,t.mTime);
    Field(*a,t.mStart);
    Field(*a,t.mEnd);
    if constexpr (std::is_same_v<Task,CUnitCallTransport>) Value(*a,t.mRetries);
    else Value(*a,t.mReserved);
}

template<class Archive> void CallTeleport(Archive* a,void* p,int,RRef*) {      // 0x6ceac0, 0x6ceb70
    using namespace ani_fields;
    auto& t=*static_cast<CUnitCallTeleport*>(p);
    Field<CCommandTask>(*a,t);
    Field<WeakPtr<Unit>>(*a,t.mCarrier);
    Value(*a,t.mReleased);
    Value(*a,t.mReserved);
    Value(*a,t.mElapsed);
    Value(*a,t.mDuration);
}
template<class Archive> void CallStaging(Archive* a,void* p,int,RRef*) {       // 0x6cec30, 0x6cecc0
    using namespace ani_fields;
    auto& t=*static_cast<CUnitCallAirStagingPlatform*>(p);
    Field<CCommandTask>(*a,t);
    Field<WeakPtr<Unit>>(*a,t.mPlatform);
    Value(*a,t.mBoarded);
}
template<class Archive> void Teleport(Archive* a,void* p,int,RRef*) {          // 0x6fa990, 0x6faad0
    using namespace ani_fields;
    auto& t=*static_cast<CUnitTeleportTask*>(p);
    Field<CCommandTask>(*a,t);
    Field(*a,t.mTarget);
    Field<WeakPtr<Unit>>(*a,t.mTeleporter);
    Field(*a,t.mRotation);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        unsigned bits{};
        a->ReadUInt(&bits);
        t.mCell={std::int16_t(bits),std::int16_t(bits>>16)};
    } else a->WriteUInt(std::uint16_t(t.mCell.x)|(unsigned(std::uint16_t(t.mCell.z))<<16));
    Value(*a,t.mCheckRange);
    Value(*a,t.mSelf);
    // The borrowed command at +0x58 follows both flags on the wire.
    RRef owner{};
    if constexpr (std::is_same_v<Archive,ReadArchive>)
        t.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&owner);
    else RWeakPtrType<CUnitCommand>::WriteTarget(a,t.mCommand,&owner);
    Value(*a,t.mElapsed);
    Value(*a,t.mDuration);
}
} // namespace

void COMMAND_RegisterTransportTasks() {
    COMMAND_RegisterBuildTasks();
    COORDS_RegisterReflection();
    TRANSFORM_RegisterReflection();
    TARGET_RegisterReflection();
    CUnitCommand::RegisterReflection();
    static BlueprintType<CUnitAssistMoveTask> assist("CUnitAssistMoveTask",
                                                     ".?AVCUnitAssistMoveTask@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitAssistMoveTask> assistFields(LoadAssist,SaveAssist);
    static BlueprintType<CUnitCallTransport> air("CUnitCallTransport",
                                                ".?AVCUnitCallTransport@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCallTransport> airFields(
        Pickup<ReadArchive,CUnitCallTransport>,Pickup<WriteArchive,CUnitCallTransport>);
    static BlueprintType<CUnitCallLandTransport> land("CUnitCallLandTransport",
                                                     ".?AVCUnitCallLandTransport@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCallLandTransport> landFields(
        Pickup<ReadArchive,CUnitCallLandTransport>,Pickup<WriteArchive,CUnitCallLandTransport>);
    static BlueprintType<CUnitCallTeleport> call("CUnitCallTeleport",
                                               ".?AVCUnitCallTeleport@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCallTeleport> callFields(
        CallTeleport<ReadArchive>,CallTeleport<WriteArchive>);
    static BlueprintType<CUnitCallAirStagingPlatform> staging("CUnitCallAirStagingPlatform",
        ".?AVCUnitCallAirStagingPlatform@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCallAirStagingPlatform> stagingFields(
        CallStaging<ReadArchive>,CallStaging<WriteArchive>);
    static BlueprintType<CUnitTeleportTask> teleport("CUnitTeleportTask",
                                                   ".?AVCUnitTeleportTask@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitTeleportTask> teleportFields(Teleport<ReadArchive>,Teleport<WriteArchive>);
    COMMAND_RegisterCargoTasks();
}
} // namespace Moho
