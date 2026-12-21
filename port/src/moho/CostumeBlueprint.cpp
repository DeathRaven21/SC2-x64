#include "CostumeBlueprint.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "GameRules.h"
#include "gpg/RVectorType.h"
#include <algorithm>

namespace Moho {
namespace {
using Ornament=REntityCostumeOrnamentBlueprint;
using Entry=REntityCostumeSetEntryBlueprint;
using Strings=std::vector<std::string>;

void DefineOrnament(BlueprintType<Ornament>& type) {                           // 0x561010 / 0x5610e0
    type.Field<std::string>("BoneName",offsetof(Ornament,mBoneName),"Name of bone");
    type.Field<std::string>("OrnamentMesh",offsetof(Ornament,mOrnamentMesh),"Name of mesh blueprint for ornament");
    type.Field<float>("Scale",offsetof(Ornament,mScale),"Scale value for rendering");
    type.Field<gpg::Vector3>("Offset",offsetof(Ornament,mOffset),"Offset value for attachment");
    type.Field<float>("Yaw",offsetof(Ornament,mYaw),"Yaw orientation for attachment");
    type.Field<float>("Pitch",offsetof(Ornament,mPitch),"Pitch orientation for attachment");
    type.Field<float>("Roll",offsetof(Ornament,mRoll),"Roll orientation for attachment");
}

void DefineEntry(BlueprintType<Entry>& type) {                                 // 0x561820 / 0x5618f0
    type.Field<std::string>("CostumeName",offsetof(Entry,mCostumeName),"Name of costume");
    type.Field<Strings>("RequiredUnitCategories",offsetof(Entry,mRequiredUnitCategories),
        "Set of categories a unit must be in to use this costume");
    type.Field<Strings>("DisallowedUnitCategories",offsetof(Entry,mDisallowedUnitCategories),
        "Set of categories a unit may not be in to use this costume");
    type.Field<Strings>("Buffs",offsetof(Entry,mBuffs),"Vector of buffs to apply when this costume is used");
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void DefineCostume(BlueprintType<REntityCostumeBlueprint>& type) {             // 0x561240 / 0x561320
    using T=REntityCostumeBlueprint;
    type.Base<RBlueprint>();
    type.Field<std::string>("EntityMesh",offsetof(T,mEntityMesh),"Name of mesh blueprint for entity mesh");
    type.Field<Strings>("CostumeCategories",offsetof(T,mCostumeCategories),
        "Set of strings defining categories this costume is in");
    type.Field<std::vector<Ornament>>("Ornaments",offsetof(T,mOrnaments),
        "Vector of EntityCostumeOrnamentBlueprint structures");
}

void DefineSet(BlueprintType<REntityCostumeSetBlueprint>& type) {              // 0x561a20
    type.Base<RBlueprint>();
    type.Field<std::vector<Entry>>("Costumes",offsetof(REntityCostumeSetBlueprint,mCostumes),
        "Name of mesh blueprint for entity mesh");
}
#pragma clang diagnostic pop
} // namespace

bool REntityCostumeBlueprint::HasCategory(const std::string& key) const {
    return std::find(mCostumeCategories.begin(),mCostumeCategories.end(),key)!=mCostumeCategories.end();
}

void COSTUME_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    BOUNDS_RegisterReflection();
    gpg::RTYPE_RegisterStringVector();
    static BlueprintType<Ornament> ornament(
        "REntityCostumeOrnamentBlueprint",".?AVREntityCostumeOrnamentBlueprint@Moho@@",DefineOrnament);
    static BlueprintType<REntityCostumeBlueprint> costume(
        "REntityCostumeBlueprint",".?AVREntityCostumeBlueprint@Moho@@",DefineCostume);
    static BlueprintType<Entry> entry(
        "REntityCostumeSetEntryBlueprint",".?AVREntityCostumeSetEntryBlueprint@Moho@@",DefineEntry);
    static BlueprintType<REntityCostumeSetBlueprint> set(
        "REntityCostumeSetBlueprint",".?AVREntityCostumeSetBlueprint@Moho@@",DefineSet);
    gpg::RTYPE_RegisterVector<Ornament>(
        ".?AV?$vector@VREntityCostumeOrnamentBlueprint@Moho@@"
        "V?$allocator@VREntityCostumeOrnamentBlueprint@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<Entry>(
        ".?AV?$vector@VREntityCostumeSetEntryBlueprint@Moho@@"
        "V?$allocator@VREntityCostumeSetEntryBlueprint@Moho@@@std@@@std@@");
    RegisterBlueprintArchive<REntityCostumeBlueprint,&RRuleGameRules::FindCostume>();       // 0x561420 / 0x561510
    RegisterBlueprintArchive<REntityCostumeSetBlueprint,&RRuleGameRules::FindCostumeSet>(); // 0x561bd0 / 0x561cc0
}
} // namespace Moho
