#pragma once
#include "GSMGameData.h"
#include <cstdlib>

namespace Moho {
// Both list parsers read this contiguous sequence after choosing their own
// display name. Friend searches use the persona, general searches the lobby.
template<class Read>
void ReadLobbyOptions(GSMGameData& game,const Read& text) {
    const auto number=[&](const char* key) { return std::atoi(text(key).c_str()); };
    game.mUnknown08=static_cast<long long>(std::strtoull(text("OwnerId").c_str(),nullptr,10));
    game.mUnknown48=text("ScenarioName");
    game.mUnknown64=text("ScenarioFilePath");
    game.mVictory=text("VictoryCondition");
    game.mUnknownD0=text("CheatsEnabled")=="1";
    game.mUnknown100=text("FogOfWar");
    game.mUnknown11C=text("PreBuiltUnits");
    game.mUnknown138=text("NoRushOption");
    game.mUnknown154=text("AllowObservers")=="1";
    game.mUnknown24=static_cast<unsigned char>(number("MaxSlots"));
    game.mUnknown25=static_cast<unsigned char>(number("SlotsInUse"));
    game.mUnknownD4=number("Timeouts");
    game.mUnitCap=number("Unitcap");
    game.mUnknown17C=number("HasPassword")==1;
    game.mUnknown180=text("Password");
    game.mUnknown19C=number("PrivateGame")==1;
}
} // namespace Moho
