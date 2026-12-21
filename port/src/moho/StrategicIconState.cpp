#include "StrategicIconState.h"
#include "BatchCache.h"
#include "LuaTable.h"
#include "ScriptColor.h"
#include "SimulationEnums.h"

namespace Moho::draw {
StrategicIconState::StrategicIconState(BatchTextureCache& textures,
                                       const LuaObject& colorEnvironment) {    // 0xa5e7a0
    icons.white=textures.Solid(0xffffffffu);
    layers[Surface].reserve(512);
    layers[Air].reserve(512);
    layers[Priority].reserve(64);
    layers[Selected].reserve(128);
    layers[Status].reserve(128);
    auto palette=LuaRawField(colorEnvironment,"GameColors");
    auto team=LuaRawField(palette,"TeamColorMode");
    colors.self=SCR_Color(LuaRawField(team,"Self"));
    colors.alliance[ALLIANCE_Ally]=SCR_Color(LuaRawField(team,"Ally"));
    colors.alliance[ALLIANCE_Enemy]=SCR_Color(LuaRawField(team,"Enemy"));
    colors.alliance[ALLIANCE_Neutral]=SCR_Color(LuaRawField(team,"Neutral"));
    colors.unidentified=SCR_Color(LuaRawField(palette,"UnidentifiedColor"));
}
} // namespace Moho::draw
