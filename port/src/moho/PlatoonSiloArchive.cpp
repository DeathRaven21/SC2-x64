#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "PlatoonNUC.h"
#include "PlatoonSilo.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class A> void Cannon(A* a,void* p,int version,RRef*) {               // 0x8fd730, 0x8fd7f0
    auto& task=*static_cast<PlatoonNUCTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    Value(*a,task.mRange);
    Field<WeakPtr<Unit>>(*a,task.mCannon);
    if (version>0) Field(*a,task.mCargo);
}

template<class A> void Nuke(A* a,void* p,int version,RRef*) {                 // 0x8fef60, 0x8feff0
    auto& task=*static_cast<PlatoonNukeTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    Value(*a,task.mRange);
    Value(*a,task.mArmed);
    Value(*a,task.mLaunchers);
    if (version>1) Value(*a,task.mMissileMass);
}

template<class A> void Melter(A* a,void* p,int,RRef*) {                       // 0x900070, 0x900140
    auto& task=*static_cast<PlatoonShieldMelterTask*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    Value(*a,task.mRange);
    Value(*a,task.mRadius);
    Field<WeakPtr<Unit>>(*a,task.mLauncher);
    Field<WeakPtr<UnitWeapon>>(*a,task.mWeapon);
}
} // namespace

void RegisterSilos() {
    ENTITYSET_RegisterReflection();
    UnitWeapon::RegisterWeakReflection();
    Register<PlatoonNUCTask,false,1>("PlatoonNUCTask",".?AVPlatoonNUCTask@Moho@@",
        Cannon<ReadArchive>,Cannon<WriteArchive>);
    Register<PlatoonNukeTask,false,2>("PlatoonNukeTask",".?AVPlatoonNukeTask@Moho@@",
        Nuke<ReadArchive>,Nuke<WriteArchive>);
    Register<PlatoonShieldMelterTask,false>("PlatoonShieldMelterTask",".?AVPlatoonShieldMelterTask@Moho@@",
        Melter<ReadArchive>,Melter<WriteArchive>);
}
} // namespace Moho::plan_archive
