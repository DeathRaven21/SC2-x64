#pragma once
#include "Platoon.h"

namespace Moho {
// Values index the switch at 0x843a98. Slot 3 rejects every candidate.
enum class PlatoonTargetMetric : unsigned {
    Nearest=0,Farthest=1,HighestCost=2,LowestDefenses=4,LowestHealth=5
};

Unit* SelectReconTarget(const CPlatoon&,ESquadClass,const EntityCategory&,
                        PlatoonTargetMetric,EAlliance,bool requireAttack,
                        const gpg::Vector3& origin,float radius);             // 0x8435d0
Unit* SelectReconTarget(const CPlatoon&,ESquadClass,const EntityCategory&,
                        PlatoonTargetMetric,EAlliance,bool requireAttack);    // 0x843ab0
} // namespace Moho
