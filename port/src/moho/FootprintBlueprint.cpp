#include "FootprintBlueprint.h"
#include "BlueprintType.h"
#include "CoordsReflect.h"
#include "SerializedEnum.h"
#include "gpg/RListType.h"

namespace Moho {
namespace {
void DefineNamed(BlueprintType<SNamedFootprint>& type) {                       // 0x5666a0
    type.Base<SFootprint>();                                                  // 0x567070
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
    type.Field<std::string>("Name",offsetof(SNamedFootprint,mName),nullptr,0);
    type.Field<int>("Index",offsetof(SNamedFootprint,mIndex),nullptr,0);
#pragma clang diagnostic pop
}
void DefineSet(BlueprintType<SRuleFootprintsBlueprint>& type) {                // 0x566820 / 0x5670d0
    type.Field<std::list<SNamedFootprint>>("Footprints",0,nullptr,0);
}
} // namespace

void FOOTPRINT_RegisterReflection() {
    COORDS_RegisterReflection();
    // The plural prefix at 0x566550 intentionally differs from both tokens.
    // Neither name is shortened by the enum type.
    static constexpr gpg::REnumValue names[]{
        {FPFLAG_None,"FPFLAG_None"},
        {FPFLAG_IgnoreStructures,"FPFLAG_IgnoreStructures"}
    };
    static detail::SerializedEnumInfo flags(typeid(EFootprintFlags),"EFootprintFlags",
        ".?AW4EFootprintFlags@Moho@@","FPFLAGS_",names,2);                     // 0x566490
    static BlueprintType<SNamedFootprint> named(
        "SNamedFootprint",".?AUSNamedFootprint@Moho@@",DefineNamed);           // 0x566640
    static BlueprintType<SRuleFootprintsBlueprint> set(
        "SRuleFootprintsBlueprint",".?AUSRuleFootprintsBlueprint@Moho@@",DefineSet); // 0x5667c0
    gpg::RTYPE_RegisterList<SNamedFootprint>(
        ".?AV?$list@USNamedFootprint@Moho@@V?$allocator@USNamedFootprint@Moho@@@std@@@std@@");
}

} // namespace Moho
