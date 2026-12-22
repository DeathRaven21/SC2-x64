#include "SkirmishMenu.h"
#include "SharedRandom.h"

namespace Moho {
void SkirmishMenu::SetTeam(int seat,int team) {
    if (!Current()) return;
    GSMPlayerData player;
    ReadPlayer(seat,player);
    player.mUnknown24=team;
    SubmitPlayer(player);
}

void SkirmishMenu::SetColor(int seat,int color) {
    if (!Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    GSMPlayerData player;
    ReadPlayer(seat,player);
    for (const auto& entry:game.mPlayers) {
        const auto& other=entry.second;
        if (other.mUnknown10!=player.mUnknown10 && other.mUnknown1C==color && !other.mUnknown2B)
            return;
    }
    player.mUnknown1C=player.mUnknown20=color;
    SubmitPlayer(player);
}

void SkirmishMenu::SetFaction(int seat,int faction) {
    if (!Current()) return;
    GSMPlayerData player;
    ReadPlayer(seat,player);
    player.mUnknown34=faction==3;
    if (player.mUnknown34)
        faction=int(host.random?host.random(3):SharedRandom::Get().Integer(3));
    if (!player.mUnknown2A) {
        names.Release(player.mUnknown29,player.mUnknown40.c_str());
        player.mUnknown40=names.Pick(faction,host.random);
    }
    player.mUnknown29=static_cast<unsigned char>(faction);
    SubmitPlayer(player);
}
} // namespace Moho
