#include "FireWeaponReflect.h"
#include "BlueprintType.h"
#include "CommandActionReflect.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
namespace {
using namespace gpg;
void Load(ReadArchive* a,void* object,int,RRef*) {                            // 0x7ea340
    auto& task=*static_cast<CFireWeaponTask*>(object);
    RRef owner{};
    a->Read(RTYPE_Of<CTask>(),static_cast<CTask*>(&task),&owner);
    ReadUnitWeapon(*a,task.mWeapon,&owner);
    task.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&owner);
    a->ReadInt(&task.mTicks);
}

void Save(WriteArchive* a,void* object,int,RRef*) {                           // 0x7ea3d0
    auto& task=*static_cast<CFireWeaponTask*>(object);
    RRef owner{};
    a->Write(RTYPE_Of<CTask>(),static_cast<CTask*>(&task),&owner);
    WriteUnitWeapon(*a,task.mWeapon,&owner);
    RWeakPtrType<Unit>::WriteTarget(a,task.mUnit,&owner);
    a->WriteInt(task.mTicks);
}
} // namespace

void FIRETASK_RegisterReflection() {
    Unit::RegisterReflection();
    UnitWeapon::RegisterReflection();
    static BlueprintType<CFireWeaponTask> type("CFireWeaponTask",".?AVCFireWeaponTask@Moho@@",
        [](auto& t) {
            t.Defaults();
            t.template Base<CTask>();
        });
    static SerSaveLoadHelper<CFireWeaponTask> fields(Load,Save);
}

ReadArchive& ReadOwnedFireTask(ReadArchive& a,CFireWeaponTask*& out,RRef* owner) { // 0x7eb5e0
    auto* info=a.ReadPointer(owner);
    if (info->mObj) {
        auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<CFireWeaponTask>());
        out=static_cast<CFireWeaponTask*>(ref.mObj);
        info->mState=kTrackOwned;
    } else out=nullptr;
    return a;
}
WriteArchive& WriteOwnedFireTask(WriteArchive& a,CFireWeaponTask* task,RRef* owner) { // 0x7eb650
    a.WritePointer(REF_MakeDynamic(task),kTrackOwned,owner);
    return a;
}
} // namespace Moho
