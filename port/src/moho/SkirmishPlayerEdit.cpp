#include "SkirmishPlayerMenu.h"
#include "SkirmishMenu.h"
#include "SharedRandom.h"

namespace Moho {
void SkirmishPlayerMenu::Cycle(bool reverse) {
    if (selected) {
        switch (selected->selectionIndex) {
        case 0: Team(reverse); break;
        case 1: Faction(reverse); break;
        case 2: Color(reverse); break;
        case 3: Difficulty(reverse); break;
        }
    }
    Display();
}

void SkirmishPlayerMenu::Team(bool reverse) {
    auto& value=player.mUnknown24;
    if (value==-1) value=reverse?4:1;
    else if (value==(reverse?1:4)) value=-1;
    else value=int(reverse?unsigned(value)-1:unsigned(value)+1);
}

void SkirmishPlayerMenu::Faction(bool reverse) {
    if (!host.skirmish) return;
    auto& random=host.skirmish->host.random;
    auto& faction=player.mUnknown29;
    auto& any=player.mUnknown34;
    const int previous=faction;
    // In reverse, faction zero enters the random branch before checking
    // whether the previous draw was itself random.
    if (reverse?faction==0:(!any && faction==2)) {
        faction=static_cast<unsigned char>(random?random(3):SharedRandom::Get().Integer(3));
        any=true;
    } else {
        if (any) faction=reverse?2:0;
        else faction=static_cast<unsigned char>(reverse?faction-1:faction+1);
        any=false;
    }
    if (!player.mUnknown2A) {
        auto& names=host.skirmish->names;
        names.Release(previous,player.mUnknown40.c_str());
        player.mUnknown40=names.Pick(faction,random);
    }
}

void SkirmishPlayerMenu::Color(bool reverse) {
    auto* color=menu?menu->Find("color03"):nullptr;
    if (!color || !host.skirmish) return;
    auto& lobby=host.skirmish->host;
    if (!lobby.session) return;
    const int count=UICustomAI::FactionColors(lobby.lua,player.mUnknown29,lobby.reader);
    int index=color->userData;
    // A valid roster leaves the edited player's color available. Bound the
    // search for malformed rosters where every entry is claimed by a peer.
    for (int i=0;i<(count?count:1);++i) {
        if (reverse) index=index?int(unsigned(index)-1):count-1;
        else {
            index=int(unsigned(index)+1);
            if (index==count) index=0;
        }
        GSMGameData game;
        lobby.session->ReadGame(game);
        bool available=true;
        for (const auto& entry:game.mPlayers) {
            const auto& other=entry.second;
            if (other.mUnknown10!=player.mUnknown10 && other.mUnknown1C==index) available=false;
        }
        if (available) {
            player.mUnknown1C=player.mUnknown20=index;
            break;
        }
    }
}

void SkirmishPlayerMenu::Difficulty(bool reverse) {
    if (!host.skirmish || !host.skirmish->host.catalog) return;
    auto& catalog=*host.skirmish->host.catalog;
    unsigned index=unsigned(catalog.AIIndex(player.mDifficulty.c_str()))+1;
    const auto count=unsigned(catalog.AI().size());
    if (reverse) index=index?index-1:count;
    else index=index==count?0:index+1;
    player.mDifficulty=index?catalog.AIKey(index-1):std::string{};
}
} // namespace Moho
