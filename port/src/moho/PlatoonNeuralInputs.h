#pragma once
#include "EntitySet.h"
#include "SimulationEnums.h"
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
class CPlatoon;
struct NeuralAirOrders;
struct NeuralSurfaceOrders;

struct NeuralAttackData {
    std::vector<float> mInputs,mOutputs,mFriendly,mHostile;
    unsigned Evaluate(CPlatoon&,NeuralAirOrders&,const gpg::Vector3&);
    unsigned Evaluate(CPlatoon&,NeuralSurfaceOrders&,const gpg::Vector3&);
};

// The first fifteen inputs describe a force. Two local influence scores
// follow for the current side before the pair is normalized.
void NeuralForceStats(std::vector<float>& stats,const CPlatoon& platoon,
                      unsigned primary,unsigned secondary,float scale,UnitSet units); // 0x690010
void NeuralCombatInputs(std::vector<float>& input,std::vector<float>& own,
                        const CPlatoon&,ELayer,const gpg::Vector3& center,float radius,
                        const std::vector<float>& other,const UnitSet&);      // 0x690a80, 0x690dc0, 0x691100
void NeuralThreatPoint(std::vector<gpg::Vector3>&,const CPlatoon&,
                       const gpg::Vector3& center,float radius);              // 0x691590
} // namespace Moho
