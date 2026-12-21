#include "AbilityInfo.h"
#include "AbilityBlueprint.h"
#include "BlueprintType.h"
#include "gpg/Archive.h"

namespace Moho {

STIAbilityInfo::STIAbilityInfo(RAbilityBlueprint& blueprint,const std::string& name)
    : mBlueprint(&blueprint),mEnabled(blueprint.mInitiallyEnabled),mName(name) {}

bool STIAbilityInfo::CanActivate(int tick) const {
    if (!mBlueprint) return false;
    auto waiting=[tick](int start,float delay) {
        const int elapsed=int(unsigned(tick)-unsigned(start));
        return start!=-1 && delay>0 && delay>float(elapsed)*SecondsPerTick;
    };
    if (waiting(mActivationTick,mBlueprint->mActivationRetriggerDelay) ||
        waiting(mCooldownTick,mBlueprint->mCooldown)) return false;
    return mBlueprint->mCommandType!=EACT_Immediate || mState==EAST_Ready || mState==EAST_Interrupted;
}

void STIAbilityInfo::Activate(int tick) {
    mActivationTick=tick;
    mActivated=true;
}
void STIAbilityInfo::ResetTimers() {
    mActivationTick=mCooldownTick=-1;
    mActivated=false;
}
void STIAbilityInfo::StartCooldown(int tick) {
    mCooldownTick=tick;
    SetState(EAST_InCooldown);
}

namespace {
using namespace gpg;

void Define(BlueprintType<STIAbilityInfo>& type) {                              // 0x5401d0
    type.Copyable(); // 0x5411a0, 0x540d80, 0x5417e0, 0x540ea0
}

RAbilityBlueprint* ReadBlueprint(ReadArchive* a,RRef* owner) {                  // 0x5414d0
    auto* pointer=a->ReadPointer(owner);
    if (!pointer->mObj) return nullptr;
    auto ref=REF_UpcastStatic({pointer->mObj,pointer->mType},RTYPE_Of<RAbilityBlueprint>());
    return static_cast<RAbilityBlueprint*>(ref.mObj);
}
void LoadInfo(ReadArchive* a,void* p,int,RRef*) {                               // 0x5402f0, 0x5411e0
    auto& info=*static_cast<STIAbilityInfo*>(p);
    RRef blueprintOwner,stateOwner;
    info.mBlueprint=ReadBlueprint(a,&blueprintOwner);
    a->ReadInt(&info.mActivationTick);
    a->ReadInt(&info.mCooldownTick);
    a->Read(RTYPE_Of<EAbilityStateType>(),&info.mState,&stateOwner);
    a->ReadBool(&info.mEnabled);
    a->ReadBool(&info.mActivated);
    a->ReadString(&info.mName);
}
void SaveInfo(WriteArchive* a,void* p,int,RRef*) {                              // 0x540300, 0x541290
    auto& info=*static_cast<STIAbilityInfo*>(p);
    RRef blueprintOwner,stateOwner;
    a->WritePointer(REF_MakeDynamic(info.mBlueprint),kTrackUnowned,&blueprintOwner);
    a->WriteInt(info.mActivationTick);
    a->WriteInt(info.mCooldownTick);
    a->Write(RTYPE_Of<EAbilityStateType>(),&info.mState,&stateOwner);
    a->WriteBool(info.mEnabled);
    a->WriteBool(info.mActivated);
    a->WriteString(info.mName);
}
} // namespace

void ABILITYINFO_RegisterReflection() {
    SIM_RegisterEnums();
    ABILITY_RegisterReflection();
    static BlueprintType<STIAbilityInfo> type("STIAbilityInfo",".?AUSTIAbilityInfo@Moho@@",Define);
    static SerSaveLoadHelper<STIAbilityInfo> serializer(LoadInfo,SaveInfo);      // 0x540780
}
} // namespace Moho
