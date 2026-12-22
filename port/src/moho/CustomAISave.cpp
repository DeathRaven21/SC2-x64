#include "CustomAIMenu.h"
#include "CustomAILobby.h"
#include "GameSessionManager.h"
#include "SharedRandom.h"
#include "gpg/Str.h"

namespace Moho::UICustomAI {
void Menu::Save() {
    if (slot<0 || !host.lobby || !host.lobby->session) return;
    auto& lobby=*host.lobby;
    auto& session=*lobby.session;
    STIStringMap values;
    std::string profile;
    for (const auto& [control,base]:index.elements) {
        if (base->type==ECAIT_Selection) {
            auto& item=static_cast<AIOption<OptionSelection>&>(*base);
            auto& list=item.value;
            int i=list.SelectedIndex();
            if (item.key=="aitype" && i==-1) i=int(list.values.size())-1;
            if (i<0 || unsigned(i)>=list.values.size()) continue;
            if (item.key=="aitype") profile=list.values[i];
            values[item.key]=list.values[i];
        } else if (base->type==ECAIT_Range) {
            auto& item=static_cast<AIOption<OptionRanges>&>(*base);
            values[item.key]=gpg::STR_Printf("%1.2f",double(item.value.value));
        }
    }

    GSMPlayerData player;
    GSMGameData game;
    session.ReadGame(game);
    if (!ReadSlot(session,slot,player)) {
        unsigned count=0;
        for (const auto& [key,data]:game.mPlayers) {
            if (data.mUnknown35<game.mUnknown80 && !data.mUnknown2B) ++count;
        }
        if (count>=game.mUnknown80) return;
        // The name always comes from group zero, before choosing the faction.
        player.mUnknown40=lobby.names.Pick(0,lobby.random);
        player.mUnknown2A=false;
        player.mUnknown29=static_cast<unsigned char>(
            lobby.random?lobby.random(3):SharedRandom::Get().Integer(3));
        player.mUnknown28=static_cast<unsigned char>(slot);
        player.mUnknown10=NextPlayerIndex(game);
        player.mUnknown1C=player.mUnknown20=NextColor(session,host.lua,player.mUnknown29,lobby.reader);
        if (lobby.sessionValue) player.mUnknown24=lobby.sessionValue(session);
        player.mUnknown34=true;
        if (lobby.markSlot) lobby.markSlot(session,player.mUnknown28);
        unsigned result=0;
        if (!lobby.addPlayer || !lobby.addPlayer(session,player,result)) return;
    }
    player.mDifficulty=profile;
    player.mUnknown94=values;
    if (lobby.submitPlayer) lobby.submitPlayer(session,player,session.LocalPlayer().mUnknown10);
    settings=values;
}
} // namespace Moho::UICustomAI