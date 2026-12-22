#include "CustomAIEnums.h"
#include "SerializedEnum.h"

namespace Moho::UICustomAI {
void RegisterEnums() {
    // The type table contains the difficulty token ECAID_Hard at 3 before
    // String, and the Cheat spelling does not have the difficulty prefix.
    static constexpr gpg::REnumValue types[]={
        {ECAIT_Range,"ECAIT_Range"},{ECAIT_Selection,"ECAIT_Selection"},
        {ECAID_Hard,"ECAID_Hard"},{ECAIT_String,"ECAIT_String"}};
    static constexpr gpg::REnumValue difficulties[]={
        {ECAID_Easy,"ECAID_Easy"},{ECAID_Normal,"ECAID_Normal"},{ECAID_Hard,"ECAID_Hard"},
        {EACID_Cheat,"EACID_Cheat"},{ECAID_End,"ECAID_End"}};
    static detail::SerializedEnumInfo type(typeid(ECustomAIType),"ECustomAIType",
        ".?AW4ECustomAIType@Moho@@","ECAIT_",types,4);
    static detail::SerializedEnumInfo difficulty(typeid(ECustomAIDiff),"ECustomAIDiff",
        ".?AW4ECustomAIDiff@Moho@@","ECAID_",difficulties,5);
}

std::string DifficultyName(ECustomAIDiff value) {
    switch (value) {
    case ECAID_Normal:return "Normal";
    case ECAID_Hard:return "Hard";
    case EACID_Cheat:return "Cheat";
    default:return "Easy";
    }
}
} // namespace Moho::UICustomAI