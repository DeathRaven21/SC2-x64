#pragma once
#include "custom_ai_defs.h"
#include "gsm_game.h"
#include "../customaiload_fixture.h"

namespace customaiload {
using customaidefs::self;
using customaidefs::Byte;
using RawMap=sti32::strings::RawMap;
static void __stdcall Lock(U* guard) { Check(!guard[1] || !(guard[1]&255)); }

inline void Populate(U player,U id,U slot,const std::string& difficulty,const Values& settings) {
    Field(player+0x10)=id;
    Byte(player+0x28)=static_cast<unsigned char>(slot);
    Set(player+0x78,difficulty);
    auto& map=*reinterpret_cast<RawMap*>(player+0x94);
    for (const auto& pair:settings) sti32::strings::Insert(map,pair,true);
}
struct Session {
    U prefix[6]{};
    gsmgame::Record game;
    U tail[128]{};
    Session() {
        Check(P(&game)==P(this)+0x18);
        Field(0x18f2088)=Field(0x18f60b4)=P(this);
        HookJump(0x41b1f0,reinterpret_cast<void*>(Lock));
    }
    ~Session() { Field(0x18f2088)=Field(0x18f60b4)=0; }
    void Add(U key,U id,U slot,const std::string& diff,const Values& settings) {
        gsmgame::PlayerPair pair{key,{}};
        Populate(P(&pair.data),id,slot,diff,settings);
        U result[2]{};
        Call(0xadd560,{P(&game)+0x18,0,0,0,P(result)},{P(&pair)});
        Check(result[0] && (result[1]&255));
    }
};
struct OriginalLoad : customaidefs::OriginalDefs {
    void Lookup(Case t) {
        Session session;
        for (U j=0;j<t.Count();++j) session.Add(t.Key(j),j,t.PlayerSlot(j),t.Difficulty(j),t.Config());
        gsmplayer::Record player;
        U p=P(&player);
        Field(p+0x10)=123;
        bool found=Call(0xc758d0,{0,0,0,0,0,U(t.Slot())},{p})&255;
        Player(found,Field(p+0x10),Byte(p+0x28),Read(p+0x78),Field(p+0x9c));
        if (found) sti32::strings::Verify(*reinterpret_cast<RawMap*>(p+0x94),t.Config());
    }
    void Load(Case t) {
        Setup(t);
        if (t.FromPlayer()) {
            U args[42]{self};
            Call(0xa99820,{},{P(args+1)});
            Populate(P(args+1),0,0,t.Difficulty(0),t.Settings()?t.Config():Values{});
            Regs r{};
            call_orig(0xc334d0,&r,args,42);
        } else {
            RawMap map{};
            sti32::strings::Init(map,0);
            for (const auto& pair:t.Config()) sti32::strings::Insert(map,pair,true);
            Call(0xc338f0,{},{self,map.proxy,map.head,map.count});
        }
    }
};
} // namespace customaiload