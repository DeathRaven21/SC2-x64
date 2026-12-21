#include "VendorBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
template<class Item> void DefineItem(BlueprintType<Item>& type) {
    type.template Base<RBlueprint>();
    if constexpr (std::is_same_v<Item,RVendorCostumeItemBlueprint>)
        type.template Field<std::string>("CostumeSet",offsetof(Item,mCostumeSet),"Costume Set associated with this item");
    else
        type.template Field<std::string>("WeaponLabel",offsetof(Item,mWeaponLabel),"Costume Set associated with this item");
    type.template Field<std::string>("DisplayName",offsetof(Item,mDisplayName),"Display name for in-vendor use");
    type.template Field<std::string>("Icon",offsetof(Item,mIcon),"Icon to use for in-vendor rendering");
    type.template Field<float>("Price",offsetof(Item,mPrice),"Price of item");
}

void DefineVendor(BlueprintType<RVendorBlueprint>& type) {                    // 0x622870 / 0x622950
    using T=RVendorBlueprint;
    type.Base<RBlueprint>();
    type.Field<std::string>("DisplayName",offsetof(T,mDisplayName),"Name of vendor to display in UI");
    type.Field<std::string>("Icon",offsetof(T,mIcon),"Texture to use for vendor in UI");
    type.Field<std::vector<std::string>>("CostumeItems",offsetof(T,mCostumeItems),"List of items in the vendor");
    type.Field<std::vector<std::string>>("WeaponItems",offsetof(T,mWeaponItems),"List of items in the vendor");
}
#pragma clang diagnostic pop
} // namespace

void VENDOR_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    gpg::RTYPE_RegisterStringVector();
    static BlueprintType<RVendorCostumeItemBlueprint> costume(                  // 0x621cb0 / 0x621df0
        "RVendorCostumeItemBlueprint",".?AVRVendorCostumeItemBlueprint@Moho@@",DefineItem);
    static BlueprintType<RVendorWeaponItemBlueprint> weapon(                    // 0x622260 / 0x6223a0
        "RVendorWeaponItemBlueprint",".?AVRVendorWeaponItemBlueprint@Moho@@",DefineItem);
    static BlueprintType<RVendorBlueprint> vendor(                             // 0x622810
        "RVendorBlueprint",".?AVRVendorBlueprint@Moho@@",DefineVendor);
    RegisterBlueprintArchive<RVendorCostumeItemBlueprint,&RRuleGameRules::FindVendorCostumeItem>();
    // 0x6225b0 deliberately follows the observed +0xbc lookup and 0x623270
    // reference type, even though ordinary weapon-item lookup uses +0xc0.
    RegisterBlueprintArchive<RVendorWeaponItemBlueprint,&RRuleGameRules::FindVendorCostumeItem>();
    RegisterBlueprintArchive<RVendorBlueprint,&RRuleGameRules::FindVendor>();
}
} // namespace Moho
