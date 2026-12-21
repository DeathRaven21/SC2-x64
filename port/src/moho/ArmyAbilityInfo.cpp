#include "ArmyAbilityInfo.h"
#include "BlueprintType.h"
#include "LuaTable.h"
#include "gpg/RFastVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
int ReadLimit(const LuaObject& table,const char* key) {
    auto value=LuaRawField(table,key);
    if (!value.Push()) return -1;
    LuaArgument arg(value.State(),-1);
    int limit=arg.IsNumber() ? arg.ToInteger() : -1;
    LuaPop(value.State(),1);
    return limit;
}

void LoadArmyAbility(ReadArchive* a,void* p,int,RRef*) {                       // 0x5fec00, 0x600270
    auto& ability=*static_cast<ArmyAbilityInfo*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<STIAbilityInfo>(),static_cast<STIAbilityInfo*>(&ability),&owner);
    a->ReadInt(&ability.mRemainingUses);
    a->ReadInt(&ability.mMaxUses);
}
void SaveArmyAbility(WriteArchive* a,void* p,int,RRef*) {                      // 0x5fec10, 0x6002d0
    auto& ability=*static_cast<ArmyAbilityInfo*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<STIAbilityInfo>(),static_cast<STIAbilityInfo*>(&ability),&owner);
    a->WriteInt(ability.mRemainingUses);
    a->WriteInt(ability.mMaxUses);
}
} // namespace

ArmyAbilityInfo::ArmyAbilityInfo(RAbilityBlueprint& bp,const std::string& name,const LuaObject& settings)
    : STIAbilityInfo(bp,name),mRemainingUses(ReadLimit(settings,"InitialUses")),
      mMaxUses(ReadLimit(settings,"MaxUses")) {}

void ArmyAbilityInfo::Activate(int tick) {
    mActivated=true;
    if (mRemainingUses!=-1) mRemainingUses=int(unsigned(mRemainingUses)-1);
    mActivationTick=tick;
}

bool ArmyAbilityInfo::CanActivate(int tick) const {
    return mRemainingUses!=0 && STIAbilityInfo::CanActivate(tick);
}

void ARMY_RegisterAbilityInfo() {
    ABILITYINFO_RegisterReflection();
    // Base fields are serialized as an STIAbilityInfo record. The original
    // reflected type itself lists no bases, fields or copy constructors.
    static BlueprintType<ArmyAbilityInfo> type("ArmyAbilityInfo",".?AUArmyAbilityInfo@Moho@@",
        [](auto& t){ t.Defaults(); });
    static SerSaveLoadHelper<ArmyAbilityInfo> fields(LoadArmyAbility,SaveArmyAbility);
    RTYPE_RegisterFastVector<ArmyAbilityInfo>(".?AV?$fastvector@UArmyAbilityInfo@Moho@@@gpg@@");
}
} // namespace Moho
