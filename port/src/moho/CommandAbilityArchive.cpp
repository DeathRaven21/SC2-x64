#include "CommandAbility.h"
#include "CommandActionReflect.h"
#include "AbilityBlueprint.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandTargetReflect.h"
#include "EffectWeak.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Text(ReadArchive& a,std::string& s) { a.ReadString(&s); }
void Text(WriteArchive& a,std::string& s) { a.WriteString(s); }

template<class A> void Weapon(A* a,void* p,int,RRef*) {                       // 0x6b2ab0 and 0x6b2ae0
    auto& state=*static_cast<AbilityTaskWeaponState*>(p);
    Text(*a,state.mLabel);
    Value(*a,state.mEnabled);
}

// 0x6b9540 and 0x6b96d0. The blueprint is at the first derived offset
// in memory but follows the command, target and effect links in the file.
template<class A> void Ability(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<CUnitAbilityTask*>(p);
    Field(*a,static_cast<CCommandTask&>(task));
    TransferUnowned(*a,task.mCommand);
    Field(*a,task.mTarget);
    Field(*a,task.mEffects);
    TransferUnowned(*a,task.mBlueprint);
    Field(*a,task.mSavedCaps);
    Field(*a,task.mAbilities);
    Field(*a,task.mWeapons);
    Text(*a,task.mPrimaryLabel);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUChar(&task.mPushClass);
    else a->WriteUChar(task.mPushClass);
}
} // namespace

void COMMAND_RegisterAbilityTask() {
    COMMAND_RegisterBuildTasks();
    CUnitCommand::RegisterReflection();
    TARGET_RegisterReflection();
    UNIT_RegisterEnums();
    ABILITY_RegisterReflection();
    ABILITY_RegisterEnableState();
    EFFECT_RegisterWeak();
    using Link=ScopedWeakPtr<IEffect>;
    static_assert(sizeof(Link)==sizeof(WeakPtr<IEffect>) && std::is_standard_layout_v<Link>);
    RTYPE_Register(&typeid(Link),RTYPE_Of<WeakPtr<IEffect>>(),".?AV?$WeakPtr@VIEffect@Moho@@@Moho@@");
    RTYPE_RegisterVector<Link>(
        ".?AV?$vector@V?$WeakPtr@VIEffect@Moho@@@Moho@@V?$allocator@V?$WeakPtr@VIEffect@Moho@@@Moho@@@std@@@std@@");
    using State=AbilityTaskWeaponState;
    static BlueprintType<State> weapon("AbilityTaskWeaponState",".?AUAbilityTaskWeaponState@Moho@@",
        [](auto& t) { t.Copyable(); });
    static SerSaveLoadHelper<State> weaponFields(Weapon<ReadArchive>,Weapon<WriteArchive>);
    RTYPE_RegisterVector<State>(
        ".?AV?$vector@UAbilityTaskWeaponState@Moho@@V?$allocator@UAbilityTaskWeaponState@Moho@@@std@@@std@@");
    static BlueprintType<CUnitAbilityTask> task("CUnitAbilityTask",".?AVCUnitAbilityTask@Moho@@",
        [](auto& t) { t.Defaults(); t.template Base<CCommandTask>(); });
    static SerSaveLoadHelper<CUnitAbilityTask> taskFields(Ability<ReadArchive>,Ability<WriteArchive>);
}
} // namespace Moho