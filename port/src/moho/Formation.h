#pragma once
#include "Broadcaster.h"

namespace Moho {
// EFormationdStatus is the spelling in the type registry.
enum EFormationdStatus : int {
    FORMATIONSTATUS_FormationUpdated=0,
    FORMATIONSTATUS_FormationAtGoal=1
};

class IFormationInstance : public Broadcaster<EFormationdStatus> {
public:
    virtual ~IFormationInstance()=default;
};

void FORMATION_RegisterReflection();
} // namespace Moho
