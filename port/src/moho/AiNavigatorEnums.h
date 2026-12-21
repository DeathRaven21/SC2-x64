#pragma once

namespace Moho {
enum EAiNavigatorStatus : int {
    AINAVSTATUS_Idle=0,
    AINAVSTATUS_Thinking=1,
    AINAVSTATUS_Steering=2
};
enum EAiNavigatorEvent : int {
    AINAVEVENT_Failed=0,
    AINAVEVENT_Aborted=1,
    AINAVEVENT_Succeeded=2
};
void NAVIGATOR_RegisterEnums();
} // namespace Moho
