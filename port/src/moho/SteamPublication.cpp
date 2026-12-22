#include "SteamConnObject.h"
#include "PatchableMetadata.h"

namespace Moho {
// CVTTSS2SI followed by an unsigned decimal conversion.
unsigned SteamConnObject::LobbyState::Rank(float value) {
    if (!(value>=-2147483648.f && value<2147483648.f)) return 0x80000000u;
    return unsigned(int(value));
}

std::pair<unsigned,unsigned> SteamConnObject::LobbyState::Bounds() const {
    const float value=float(int(rating)),low=value-range;
    return {Rank(low>0.f?low:0.f),Rank(value+range)};
}

void SteamConnObject::Publish(const GSMGameData& game) {
    std::lock_guard lock(mMutex);
    mLobby.Publish(mServices,game);
}
void SteamConnObject::LobbyState::Publish(const Services& s,const GSMGameData& game) const {
    if (state!=3 || !game.mUnknownD1 || !s.setLobbyData) return;
    const auto put=[&](const char* key,const char* value) { s.setLobbyData(id,key,value); };
    const auto number=[&](const char* key,auto value) { put(key,std::to_string(value).c_str()); };
    const auto flag=[&](const char* key,bool set) { put(key,set?"1":"0"); };

    put("aucorum",s.games.allowMultiplayer && s.games.allowMultiplayer()?"noimcl":"iamachtr");
    put("BuildVersion","Supreme Commander v0.0.1040.000000");
    flag("Ranked",game.mUnknown1A5);
    number("GSMLobbyType",game.mUnknown1A0);
    if (game.mUnknown1A0==3 || game.mUnknown1A0==4) {
        number("MatchmakingLadder",ladder);
        if (game.mUnknown1A0==3) {
            const auto [low,high]=Bounds();
            number("AverageRanking",rating);
            number("MinRanking",low);
            number("MaxRanking",high);
        } else {
            PatchableMetadata::Bracket bracket;
            if (PatchableMetadata::Get().FindBracket(float(int(rating)),bracket)) put("Bracket",bracket.name.c_str());
        }
    }
    number("OwnerId",s.friends.localUser?s.friends.localUser():Id{});
    put("name",game.mUnknown84.c_str());
    put("ScenarioName",game.mUnknown48.c_str());
    put("ScenarioFilePath",game.mUnknown64.c_str());
    put("VictoryCondition",game.mVictory.c_str());
    flag("CheatsEnabled",game.mUnknownD0);
    put("FogOfWar",game.mUnknown100.c_str());
    put("PreBuiltUnits",game.mUnknown11C.c_str());
    put("NoRushOption",game.mUnknown138.c_str());
    flag("AllowObservers",game.mUnknown154);
    number("MaxSlots",game.mUnknown24);
    number("SlotsInUse",game.mUnknown25);
    number("Timeouts",game.mUnknownD4);
    number("Unitcap",game.mUnitCap);
    flag("HasPassword",game.mUnknown17C);
    put("Password",game.mUnknown180.c_str());
    flag("PrivateGame",game.mUnknown19C);
    flag("DLC1Enabled",game.mUnknown1B7);
    if (!game.mUnknown160.empty())
        for (const auto& key:TagKeys(game.mUnknown160)) put(key.c_str(),"1");
    flag("TaggedGame",!game.mUnknown160.empty());
    put("LobbyReady","1");
}
} // namespace Moho
