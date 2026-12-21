#pragma once
#include "gpg/Geometry.h"

namespace Moho {
class AiSkirmishStrategicManager;
class CPlatoon;
struct NeuralAirOrders;
struct NeuralSurfaceOrders;

// A failed search leaves the caller's point untouched.
bool NearestSafeBase(const AiSkirmishStrategicManager&,const gpg::Vector3&,
                     gpg::Vector3& result);                                  // 0x963770
void NeuralAirRetreat(NeuralAirOrders&,CPlatoon&,const gpg::Vector3& position,
                      bool& attacked);                                       // 0x8e5980
void NeuralSurfaceRetreat(NeuralSurfaceOrders&,CPlatoon&,const gpg::Vector3& position,
                          bool& attacked,bool& landFlag74);                   // 0x8edf00, 0x8f68a0
} // namespace Moho
