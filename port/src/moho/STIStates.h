#pragma once
#include "UnitEnums.h"

namespace Moho {

// The ID serializer uses the unsigned word slots, independently of the
// signed representation used for state and target enums.
struct EntId { unsigned value; };
static_assert(sizeof(EntId)==4);

enum EEntityState : int {
    ENTITYSTATE_None=0,ENTITYSTATE_DoNotTarget=1,ENTITYSTATE_IsUsable=2
};

enum ESTITargetType : int {
    STITARGET_None=0,STITARGET_Entity=1,STITARGET_Position=2
};

enum EJobType : int {
    JOB_None=0,JOB_Build=1,JOB_Repair=2,JOB_Reclaim=3
};

void STI_RegisterStates();
} // namespace Moho
