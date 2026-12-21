#include "CommandAttackArchive.h"
#include "AniManipulatorFields.h"
#include "AttackerTypes.h"
#include "BlueprintType.h"
#include "CommandActionReflect.h"
#include "CommandAttack.h"
#include "CommandMeleeAttack.h"
#include "CommandTargetReflect.h"
#include "CoordsReflect.h"
#include "RWeakPtrType.h"

namespace Moho {
namespace {
using namespace gpg;
using Ranged=CUnitAttackTargetTask;
using Melee=CUnitMeleeAttackTargetTask;

// The command and the attacker's event channels each store a pointer to
// their own listener base. A saved pointer to either identifies the task.
template<class Event,class T>
void ListenerBase(BlueprintType<T>& type,T& sample) {
    auto* t=RTYPE_Of<Listener<Event>>();
    auto* base=static_cast<Listener<Event>*>(&sample);
    int offset=int(reinterpret_cast<std::uintptr_t>(base)-reinterpret_cast<std::uintptr_t>(&sample));
    type.AddBase({t->GetName(),t,offset});
}

template<class T>
void Describe(BlueprintType<T>& type) {                                       // 0x6bc0e0, 0x6e7580
    type.Defaults();
    type.template Base<CCommandTask>();
    T sample;
    ListenerBase<EAiAttackerEvent>(type,sample);                              // 0x6be680, 0x6e9cb0
    ListenerBase<ECommandEvent>(type,sample);                                 // 0x6be6e0, 0x6e9d10
}

// 0x6bea80, 0x6beba0, 0x6e9f90, 0x6ea0e0. The melee cell follows
// the first three flags on the wire despite its earlier position in memory.
template<class T,class Archive>
void Transfer(Archive* a,void* p,int,RRef*) {
    using namespace ani_fields;
    auto& task=*static_cast<T*>(p);
    Field<CCommandTask>(*a,task);
    RRef parent{},command{},weapon{};
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        ReadCommandTaskPointer(*a,task.mParent,&parent);
        task.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&command);
        if constexpr (std::is_same_v<T,Ranged>) ReadUnitWeapon(*a,task.mWeapon,&weapon);
    } else {
        WriteCommandTaskPointer(*a,task.mParent,&parent);
        RWeakPtrType<CUnitCommand>::WriteTarget(a,task.mCommand,&command);
        if constexpr (std::is_same_v<T,Ranged>) WriteUnitWeapon(*a,task.mWeapon,&weapon);
    }
    Field(*a,task.mTarget);
    Field(*a,task.mPosition);
    Value(*a,task.mMobile);
    Value(*a,task.mFormation);
    Value(*a,task.mFirst);
    if constexpr (std::is_same_v<T,Melee>) {
        Field(*a,task.mCell);
        Value(*a,task.mReserved);
    }
}
} // namespace

void COMMAND_RegisterAttackTasks() {
    COMMAND_RegisterActionTasks();
    ATTACKER_RegisterTypes();
    COORDS_RegisterReflection();
    static BlueprintType<Ranged> ranged("CUnitAttackTargetTask",".?AVCUnitAttackTargetTask@Moho@@",Describe);
    static BlueprintType<Melee> melee("CUnitMeleeAttackTargetTask",".?AVCUnitMeleeAttackTargetTask@Moho@@",Describe);
    static SerSaveLoadHelper<Ranged> rangedFields(Transfer<Ranged,ReadArchive>,Transfer<Ranged,WriteArchive>);
    static SerSaveLoadHelper<Melee> meleeFields(Transfer<Melee,ReadArchive>,Transfer<Melee,WriteArchive>);
}
} // namespace Moho
