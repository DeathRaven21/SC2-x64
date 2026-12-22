#pragma once
#include <map>
#include <string>

namespace Moho {
class CAiBrain;
class CArmyStats;
class Sim;
struct SimFrame;

// The simulation owns the source counters and the score script. Frames
// contain only copied strings and values, indexed by the zero-based army.
using ArmyScore=std::map<std::string,float>;
using ArmyScoreTable=std::map<int,ArmyScore>;
int CalculateArmyScore(CAiBrain&);                                            // 0x829bb0
ArmyScore CollectArmyScore(CArmyStats&);                                      // 0x823830
void PublishArmyScores(Sim&,SimFrame&);                                       // 0x87adcb
} // namespace Moho
