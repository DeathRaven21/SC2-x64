#pragma once
#include <array>
#include <memory>
#include <string>

namespace Moho {
class CIntelGrid;

enum EArmyCommandType : int { ARMYCOMMAND_None=0,ARMYCOMMAND_Ability=1 };

// Offsets refer to the original archive client. Grid slots may alias and
// all loaded grids refer to the caller's preregistered simulation map.
// 0x80c040 reads these three fields from ArmyName, PlayerName and Civilian.
struct SSTIArmyConstantData {
    unsigned mIndex=0;                                                        // +0
    std::string mArmyName,mPlayerName;                                   // +4, +0x20
    bool mCivilian=false;                                                  // +0x3c
    std::array<std::shared_ptr<CIntelGrid>,8> mGrids;                          // +0x40
};

void ARMY_RegisterConstants();
} // namespace Moho
