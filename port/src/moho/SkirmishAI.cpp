#include "SkirmishMenu.h"
#include "SkirmishPlayerMenu.h"
#include "CustomAIMenu.h"
#include "SharedRandom.h"

namespace Moho {
bool SkirmishMenu::InsertAI(GSMPlayerData& player) {
    auto& session=*host.session;
    player.mUnknown1C=player.mUnknown20=
        UICustomAI::NextColor(session,host.lua,player.mUnknown29,host.reader);
    player.mUnknown24=session.DefaultAITeam();
    session.SetSlotBit(player.mUnknown28);
    unsigned reason=0;
    return session.InsertPlayer(player,reason);
}

void SkirmishMenu::OpenPlayer(int seat) {
    if (!Current() || !host.playerOptions) return;
    GSMPlayerData player;
    const auto slot=static_cast<unsigned char>(seat);
    const bool found=host.session->ReadSlot(slot,player);
    if (!found) {
        player.mUnknown40=names.Pick(0,host.random);
        player.mUnknown28=slot;
        player.mUnknown10=unsigned(seat)+99;
        // The controller opens the editor even if insertion failed.
        InsertAI(player);
    }
    const bool local=host.session->LocalPlayer().mUnknown10==player.mUnknown10;
    if (!local && (player.mUnknown2A || !host.session->Active())) return;
    host.playerOptions->Open(local?1:3,player,!found);
}

void SkirmishMenu::SetAI(int seat,int choice) {
    if (choice<0) return;
    if (host.catalog && unsigned(choice)==host.catalog->AI().size()) {
        if (host.customAI && !host.customAI->open) host.customAI->Show(true,seat);
        return;
    }
    if (!Current()) return;
    GSMPlayerData player;
    if (!ReadPlayer(seat,player)) {
        GSMGameData game;
        host.session->ReadGame(game);
        unsigned count=0;
        for (const auto& entry:game.mPlayers) {
            const auto& other=entry.second;
            if (!other.mUnknown2B && other.mUnknown35<game.mUnknown80) ++count;
        }
        if (count>=game.mUnknown80 || !choice) return;
        player.mUnknown40=names.Pick(0,host.random);
        player.mUnknown29=static_cast<unsigned char>(
            host.random?host.random(3):SharedRandom::Get().Integer(3));
        player.mUnknown28=static_cast<unsigned char>(seat);
        player.mUnknown10=UICustomAI::NextPlayerIndex(game);
        player.mUnknown34=true;
        if (!InsertAI(player)) return;
    }
    if (!choice) RemovePlayer(player);
    else {
        player.mDifficulty=host.catalog?host.catalog->AIKey(unsigned(choice)-1):std::string{};
        SelectPlayer(player.mUnknown10);
        SubmitPlayer(player);
    }
    if (host.controller && host.selectionSound)
        host.selectionSound("SC2/SC2/Interface/XBOX360/Research/snd_UI_360_Research_Buy_Experimental");
}
} // namespace Moho
