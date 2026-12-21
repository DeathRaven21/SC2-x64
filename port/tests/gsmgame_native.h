#pragma once
#include "gsmgame_fixture.h"
#include "gsmplayer_native.h"
#include "../src/moho/GSMGameData.h"

namespace gsmgame {
inline void Transfer(GSMGameData& game,U i,bool checking) {
    Fields(i,[&](U,auto value,auto member) {
        if (checking) Check(member(game)==value);
        else member(game)=value;
    });
}
inline void Player(GSMGameData& game,U key,U index) {
    auto it=game.mPlayers.emplace(static_cast<unsigned char>(key),GSMPlayerData{});
    gsmplayer::Transfer(it->second,index,false);
}
inline void Fill(GSMGameData& game,U i) {
    Transfer(game,i,false);
    for (auto entry:Entries(i)) Player(game,entry.first,entry.second);
    for (auto& name:Options(i)) {
        game.mOptions.insert(name);
        game.mOptions.insert(name);
    }
}
inline void VerifyPlayers(GSMGameData& game,const Players& expected) {
    Check(game.mPlayers.size()==expected.size());
    auto it=game.mPlayers.begin();
    for (auto& [key,index]:expected) {
        Check(it->first==key);
        gsmplayer::Transfer(it->second,index,true);
        ++it;
    }
}
inline void Verify(GSMGameData& game,U i,bool existing=false) {
    Transfer(game,i,true);
    VerifyPlayers(game,Sorted(i,existing));
    Check(game.mOptions==Options(i));
}
inline void Runtime(GSMGameData& v,bool checking) {
    if (checking) {
        Check(v.mUnknown10 && v.mUnknownD1 && v.mUnknown1B7);
        Check(v.mUnknown2C==0x4100002c && v.mUnknown30==0x41000030 && v.mUnknown1A0==0x410001a0);
        unsigned bits=0;
        std::memcpy(&bits,&v.mUnknown1B0,sizeof(bits));
        Check(bits==0x410001b0);
    } else {
        v.mUnknown10=v.mUnknownD1=v.mUnknown1B7=true;
        v.mUnknown2C=0x4100002c;
        v.mUnknown30=0x41000030;
        v.mUnknown1A0=0x410001a0;
        unsigned bits=0x410001b0;
        std::memcpy(&v.mUnknown1B0,&bits,sizeof(bits));
    }
}
} // namespace gsmgame
