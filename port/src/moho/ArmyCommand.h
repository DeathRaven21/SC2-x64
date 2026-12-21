#pragma once
#include "ArmyConstantData.h"
#include "LuaObject.h"
#include "ResearchCommand.h"
#include "ResourceId.h"
#include "STIStates.h"
#include "SimulationCoords.h"
#include "TransformReflect.h"
#include <array>

namespace Moho {
using SimChecksum=std::array<unsigned,4>;

struct SArmyCommand {
    EArmyCommandType mType=ARMYCOMMAND_None;
    unsigned mSender=~0u;
    unsigned mArmy=~0u;
    LuaObject mData;
};
} // namespace Moho
