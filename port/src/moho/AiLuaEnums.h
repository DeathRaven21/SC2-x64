#pragma once
#include "AiEnums.h"
#include "Economy.h"
#include "SimulationEnums.h"
#include "SkirmishEnums.h"

namespace Moho {
enum ETriggerOperator : int {
    TRIGGER_GreaterThan=0,TRIGGER_GreaterThanOrEqual=1,
    TRIGGER_LessThan=2,TRIGGER_LessThanOrEqual=3
};
enum ESquadClass : int {
    SQUADCLASS_Unassigned=0,SQUADCLASS_Attack=1,SQUADCLASS_Artillery=2,
    SQUADCLASS_Guard=3,SQUADCLASS_Support=4,SQUADCLASS_Scout=5
};

void AI_LUA_RegisterEnums();
} // namespace Moho
