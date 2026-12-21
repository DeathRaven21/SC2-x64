#include "AbilityEnums.h"
#include "gpg/RType.h"

namespace Moho {
namespace {
template<class T,std::size_t N> struct EnumInfo final : gpg::REnumType {
    const char* name;
    const gpg::REnumValue (&values)[N];
    EnumInfo(const char* label,const char* descriptor,const gpg::REnumValue (&tokens)[N])
        : name(label),values(tokens) {
        gpg::RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        for (auto& entry:values) AddEnum(entry.mName,entry.mValue);
        Finish();
    }
};

template<class T,std::size_t N>
void Register(const char* name,const char* descriptor,const gpg::REnumValue (&tokens)[N]) {
    static EnumInfo<T,N> type(name,descriptor,tokens);
}
} // namespace

void ABILITY_RegisterEnums() {
    // 0x544810..0x544a00
    static constexpr gpg::REnumValue commands[]={
        {EACT_Immediate,"EACT_Immediate"},{EACT_Toggle,"EACT_Toggle"},
        {EACT_CommandMode,"EACT_CommandMode"}};
    Register<EAbilityCommandType>("EAbilityCommandType",".?AW4EAbilityCommandType@Moho@@",commands);
    // 0x544a10..0x544c60
    static constexpr gpg::REnumValue conditions[]={
        {EAACT_None,"EAACT_None"},{EAACT_Resource,"EAACT_Resource"},
        {EAACT_BuildProgress,"EAACT_BuildProgress"},{EAACT_CheckUnitState,"EAACT_CheckUnitState"}};
    Register<EAbilityActivateConditionType>("EAbilityActivateConditionType",
        ".?AW4EAbilityActivateConditionType@Moho@@",conditions);
    // 0x544c70..0x544f80
    static constexpr gpg::REnumValue targets[]={
        {EAUICTT_None,"EAUICTT_None"},{EAUICTT_Ground,"EAUICTT_Ground"},
        {EAUICTT_Friendly,"EAUICTT_Friendly"},{EAUICTT_Enemy,"EAUICTT_Enemy"},
        {EAUICTT_Nuetral,"EAUICTT_Nuetral"},{EAUICTT_Prop,"EAUICTT_Prop"}};
    Register<EAbilityUICommandTargetType>("EAbilityUICommandTargetType",
        ".?AW4EAbilityUICommandTargetType@Moho@@",targets);
    // 0x544f90..0x545180
    static constexpr gpg::REnumValue weapons[]={
        {EAWTT_None,"EAWTT_None"},{EAWTT_EnableAll,"EAWTT_EnableAll"},
        {EAWTT_DisableAll,"EAWTT_DisableAll"}};
    Register<EAbilityWeaponToggleType>("EAbilityWeaponToggleType",
        ".?AW4EAbilityWeaponToggleType@Moho@@",weapons);
}
} // namespace Moho
