#include "AiLuaEnums.h"
#include "SerializedEnum.h"

namespace Moho {
void AI_LUA_RegisterEnums() {
    SIM_RegisterEnums();
    ECON_RegisterReflection();
    AI_RegisterEnums();

    static constexpr gpg::REnumValue operators[]={                            // 0x821940
        {TRIGGER_GreaterThan,"TRIGGER_GreaterThan"},
        {TRIGGER_GreaterThanOrEqual,"TRIGGER_GreaterThanOrEqual"},
        {TRIGGER_LessThan,"TRIGGER_LessThan"},
        {TRIGGER_LessThanOrEqual,"TRIGGER_LessThanOrEqual"}};
    detail::RegisterSerializedEnum<ETriggerOperator>("ETriggerOperator",
        ".?AW4ETriggerOperator@Moho@@","TRIGGER_",operators);

    static constexpr gpg::REnumValue squads[]={                               // 0x83fa70
        {SQUADCLASS_Unassigned,"SQUADCLASS_Unassigned"},
        {SQUADCLASS_Attack,"SQUADCLASS_Attack"},
        {SQUADCLASS_Artillery,"SQUADCLASS_Artillery"},
        {SQUADCLASS_Guard,"SQUADCLASS_Guard"},
        {SQUADCLASS_Support,"SQUADCLASS_Support"},
        {SQUADCLASS_Scout,"SQUADCLASS_Scout"}};
    detail::RegisterSerializedEnum<ESquadClass>("ESquadClass",
        ".?AW4ESquadClass@Moho@@","SQUADCLASS_",squads);

    SKIRMISH_RegisterEnums();
}
} // namespace Moho
