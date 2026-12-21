#include "BuildTaskArchive.h"
#include "BlueprintType.h"
#include "BuildTaskHelper.h"
#include "RWeakPtrType.h"
#include "SimReflect.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;
// Both records reference the builder and simulation without ownership. Only
// the target carries intrusive weak-link semantics during restoration.
template<class Helper>
void Load(ReadArchive* a,void* object,int,RRef*) {                            // 0x6c8d70, 0x6c8f40
    auto& h=*static_cast<Helper*>(object);
    RRef owner{};
    h.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&owner);
    ReadSim(*a,h.mSim,&owner);
    a->Read(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&h.mTarget),&owner);
    if constexpr (std::is_same_v<Helper,CBuildTaskHelper>) a->ReadFloat(&h.mBonus);
    a->ReadFloat(&h.mIncrement);
    if constexpr (std::is_same_v<Helper,CBuildTaskHelper>) {
        a->ReadFloat(&h.mPrevious);
        a->ReadFloat(&h.mRelease);
        a->ReadString(&h.mMode);
    }
    a->ReadBool(&h.mActive);
}

template<class Helper>
void Save(WriteArchive* a,void* object,int,RRef*) {                           // 0x6c8e40, 0x6c8fe0
    auto& h=*static_cast<Helper*>(object);
    RRef owner{};
    RWeakPtrType<Unit>::WriteTarget(a,h.mUnit,&owner);
    WriteSim(*a,h.mSim,&owner);
    a->Write(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&h.mTarget),&owner);
    if constexpr (std::is_same_v<Helper,CBuildTaskHelper>) a->WriteFloat(LoadX87(h.mBonus));
    a->WriteFloat(LoadX87(h.mIncrement));
    if constexpr (std::is_same_v<Helper,CBuildTaskHelper>) {
        a->WriteFloat(LoadX87(h.mPrevious));
        a->WriteFloat(LoadX87(h.mRelease));
        a->WriteString(h.mMode);
    }
    a->WriteBool(h.mActive);
}
} // namespace

void COMMAND_RegisterBuildHelpers() {
    Unit::RegisterReflection();
    SIM_RegisterReflection();
    static BlueprintType<CBuildTaskHelper> build("CBuildTaskHelper",".?AVCBuildTaskHelper@Moho@@",nullptr);
    static SerSaveLoadHelper<CBuildTaskHelper> buildFields(Load<CBuildTaskHelper>,Save<CBuildTaskHelper>);
    static BlueprintType<CRepairTaskHelper> repair("CRepairTaskHelper",".?AVCRepairTaskHelper@Moho@@",nullptr);
    static SerSaveLoadHelper<CRepairTaskHelper> repairFields(Load<CRepairTaskHelper>,Save<CRepairTaskHelper>);
}
} // namespace Moho
