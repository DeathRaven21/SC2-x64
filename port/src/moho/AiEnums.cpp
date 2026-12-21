#include "AiEnums.h"
#include "SerializedEnum.h"

namespace Moho {
void AI_RegisterEnums() {                                                      // 0x62aed0..0x62b1a0
    static constexpr gpg::REnumValue entries[]={
        {COMPARE_Closest,"COMPARE_Closest"},{COMPARE_Furthest,"COMPARE_Furthest"},
        {COMPARE_HighestValue,"COMPARE_HighestValue"},{COMPARE_LeastDefended,"COMPARE_LeastDefended"},
        {COMPARE_Weakest,"COMPARE_Weakest"}};
    static detail::SerializedEnumInfo type(typeid(ECompareType),"ECompareType",
        ".?AW4ECompareType@Moho@@","COMPARE_",entries,sizeof(entries)/sizeof(*entries));
}
} // namespace Moho
