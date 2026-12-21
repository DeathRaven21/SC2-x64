#include "CommandActionReflect.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandFire.h"
#include "CommandInteract.h"
#include "CommandTargetReflect.h"
#include "RWeakPtrType.h"
#include "SimulationEnums.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
gpg::ReadArchive& ReadUnitWeapon(gpg::ReadArchive& a,UnitWeapon*& out,gpg::RRef* owner) {
    out=RWeakPtrType<UnitWeapon>::ReadTarget(&a,owner);
    return a;
}
gpg::WriteArchive& WriteUnitWeapon(gpg::WriteArchive& a,UnitWeapon* weapon,gpg::RRef* owner) {
    a.WritePointer(gpg::REF_MakeDynamic(weapon),gpg::kTrackUnowned,owner);        // 0x68fc60
    return a;
}

namespace {
using namespace gpg;
template<class T> void Describe(BlueprintType<T>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
}

void LoadFire(ReadArchive* a,void* p,int,RRef*) {                              // 0x6d6310, 0x6d9690
    auto& task=*static_cast<CUnitFireAtTask*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    ReadCommandTaskPointer(*a,task.mParent,&owner);
    a->Read(RTYPE_Of<CAiTarget>(),&task.mTarget,&owner);
    ReadUnitWeapon(*a,task.mWeapon,&owner);
    a->Read(RTYPE_Of<ESiloType>(),&task.mSilo,&owner);
}
void SaveFire(WriteArchive* a,void* p,int,RRef*) {                             // 0x6d6320, 0x6d9770
    auto& task=*static_cast<CUnitFireAtTask*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    WriteCommandTaskPointer(*a,task.mParent,&owner);
    a->Write(RTYPE_Of<CAiTarget>(),&task.mTarget,&owner);
    WriteUnitWeapon(*a,task.mWeapon,&owner);
    a->Write(RTYPE_Of<ESiloType>(),&task.mSilo,&owner);
}

// The command and target are both unowned. Only the target participates
// in the unit's weak chain. The base task separately records mUnit.
template<class T> void LoadInteraction(ReadArchive* a,void* p,int,RRef*) {     // 0x6d9880, 0x6d99d0
    auto& task=*static_cast<T*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    task.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&owner);
    a->Read(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&task.mTarget),&owner);
}
template<class T> void SaveInteraction(WriteArchive* a,void* p,int,RRef*) {    // 0x6d9920, 0x6d9a70
    auto& task=*static_cast<T*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    RWeakPtrType<CUnitCommand>::WriteTarget(a,task.mCommand,&owner);
    a->Write(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&task.mTarget),&owner);
}
} // namespace

void COMMAND_RegisterActionTasks() {
    COMMAND_RegisterBuildTasks();
    UnitWeapon::RegisterReflection();
    CUnitCommand::RegisterReflection();
    TARGET_RegisterReflection();
    SIM_RegisterEnums();
    COMMAND_RegisterCaptureAndReclaim();
    COMMAND_RegisterAbilityTask();
    COMMAND_RegisterCarrierTasks();
    COMMAND_RegisterFerryTasks();
    static BlueprintType<CUnitFireAtTask> fire("CUnitFireAtTask",".?AVCUnitFireAtTask@Moho@@",Describe);
    static BlueprintType<CUnitResurrectTask> resurrect("CUnitResurrectTask",
                                                     ".?AVCUnitResurrectTask@Moho@@",Describe);
    static BlueprintType<CUnitOpenVendorTask> vendor("CUnitOpenVendorTask",
                                                   ".?AVCUnitOpenVendorTask@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitFireAtTask> fireFields(LoadFire,SaveFire);
    static SerSaveLoadHelper<CUnitResurrectTask> resurrectFields(LoadInteraction<CUnitResurrectTask>,
                                                               SaveInteraction<CUnitResurrectTask>);
    static SerSaveLoadHelper<CUnitOpenVendorTask> vendorFields(LoadInteraction<CUnitOpenVendorTask>,
                                                             SaveInteraction<CUnitOpenVendorTask>);
}
} // namespace Moho
