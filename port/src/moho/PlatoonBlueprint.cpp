#include "PlatoonBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
void SquadFields(BlueprintType<RSquadMakeup>& type) {                           // 0x575c70
    type.Field<std::string>("Category",offsetof(RSquadMakeup,mCategory),
        "String representing the category of the units for this squad.");
    type.Field<int>("UnitMin",offsetof(RSquadMakeup,mUnitMin),
        "The minimum number of units this squad uses of the given category unit.");
    type.Field<int>("UnitMax",offsetof(RSquadMakeup,mUnitMax),
        "The maximum number of units this squad uses of the given category unit.");
    type.Field<std::string>("Squad",offsetof(RSquadMakeup,mSquad),
        "The name of the squad these units are added to in the platoon.");
    type.Field<std::string>("FormationName",offsetof(RSquadMakeup,mFormationName),
        "The formation this squad will use.");
}
void PlatoonFields(BlueprintType<RPlatoonBlueprint>& type) {                    // 0x575df0
    type.Base<RBlueprint>();                                                     // 0x5771b0
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
    type.Field<std::vector<RSquadMakeup>>("GlobalSquads",offsetof(RPlatoonBlueprint,mGlobalSquads),
        "All the squads that combine to make this platoon.");                   // 0x577210
#pragma clang diagnostic pop
}
} // namespace

void PLATOON_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    static BlueprintType<RSquadMakeup> squad(
        "RSquadMakeup",".?AVRSquadMakeup@Moho@@",SquadFields);                // 0x1068f40
    static BlueprintType<RPlatoonBlueprint> platoon(
        "RPlatoonBlueprint",".?AVRPlatoonBlueprint@Moho@@",PlatoonFields);    // 0x1068f60
    gpg::RTYPE_RegisterVector<RSquadMakeup>(                                     // 0x1068ff0
        ".?AV?$vector@VRSquadMakeup@Moho@@V?$allocator@VRSquadMakeup@Moho@@@std@@@std@@");
    RegisterBlueprintArchive<RPlatoonBlueprint,&RRuleGameRules::FindPlatoon>();
}

gpg::RType* RPlatoonBlueprint::GetClass() const { return gpg::RTYPE_Of<RPlatoonBlueprint>(); }
gpg::RRef RPlatoonBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }
} // namespace Moho
