#include "AiNavigatorEnums.h"
#include "SerializedEnum.h"

namespace Moho {
void NAVIGATOR_RegisterEnums() {
    static constexpr gpg::REnumValue status[]={                               // 0x65fa70
        {AINAVSTATUS_Idle,"AINAVSTATUS_Idle"},
        {AINAVSTATUS_Thinking,"AINAVSTATUS_Thinking"},
        {AINAVSTATUS_Steering,"AINAVSTATUS_Steering"}};
    detail::RegisterSerializedEnum<EAiNavigatorStatus>("EAiNavigatorStatus",
        ".?AW4EAiNavigatorStatus@Moho@@","AINAVSTATUS_",status);

    static constexpr gpg::REnumValue events[]={                               // 0x65fce0
        {AINAVEVENT_Failed,"AINAVEVENT_Failed"},
        {AINAVEVENT_Aborted,"AINAVEVENT_Aborted"},
        {AINAVEVENT_Succeeded,"AINAVEVENT_Succeeded"}};
    detail::RegisterSerializedEnum<EAiNavigatorEvent>("EAiNavigatorEvent",
        ".?AW4EAiNavigatorEvent@Moho@@","AINAVEVENT_",events);
}
} // namespace Moho
