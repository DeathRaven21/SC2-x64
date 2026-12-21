#pragma once
#include <vector>

namespace gpg { struct Vector3; }
namespace Moho {
class CommandLine;
class CPlatoon;
struct NeuralAirOrders;
struct NeuralSurfaceOrders;

int HighestNeuralScore(const std::vector<float>& values,float& maximum);       // 0x6914f0

struct NeuralPlatoonDecision {
    float Air(NeuralAirOrders&,CPlatoon&,const gpg::Vector3& position,
              const std::vector<float>& inputs,std::vector<float> outputs,
              const CommandLine* args=nullptr);                              // 0x8e4440
    float Surface(NeuralSurfaceOrders&,CPlatoon&,const gpg::Vector3& position,
                  const std::vector<float>& inputs,std::vector<float> outputs,
                  const CommandLine* args=nullptr);                          // 0x8ec840, 0x8f53e0
    int mAction=-1;                                                          // +0xc0
    bool mAttacked=false;                                                    // +0x96, land +0x9a
    bool mLandFlag74=false;                                                  // land +0x74
};
} // namespace Moho
