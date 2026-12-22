#pragma once
#include "FriendFinder.h"
#include "asyncnetwork_native.h"
#include "friendfinder_fixture.h"

namespace friendfinder {
using gamefinder::Listing;
inline void Record(const GSMGameData& game) {
    Listing{Id(game.mId),Id(game.mUnknown08),game.mUnknown38,game.mUnknown84,
            game.mUnknown48,game.mUnknown64,game.mVictory,game.mUnknown100,
            game.mUnknown11C,game.mUnknown138,game.mUnknown180,game.mUnitCap,
            game.mUnknownD4,game.mUnknown24,game.mUnknown25,game.mUnknown1A0,
            game.mUnknownD0,game.mUnknown154,game.mUnknown17C,game.mUnknown19C,
            game.mUnknown1A5,game.mUnknown1B7,game.mUnknown1A8,game.mUnknown1AC,
            game.mUnknown1B0}.Print();
}
inline Moho::FriendFinder::Services Services(Trial& t,asyncnetwork::Queue& q) {
    Moho::FriendFinder::Services s;
    s.worker=q.Services();
    s.friendCount=[&](U flags) { return t.Count(flags); };
    if (t.user()) s.localUser=[&] { return t.user(); };
    s.friendByIndex=[&](U index,U flags) { return t.Peer(index,flags); };
    s.runCallbacks=[&] { t.Step(); };
    s.gamePlayed=[&](Id id,Moho::FriendFinder::Session& session) {
        return t.Played(id,session.game,session.lobby);
    };
    s.persona=[&](Id id) { return t.Name(id); };
    s.data=[&](Id lobby,const char* key) { return t.Get(lobby,key); };
    s.requestData=[&](Id lobby) { t.Request(lobby); };
    return s;
}
} // namespace friendfinder
