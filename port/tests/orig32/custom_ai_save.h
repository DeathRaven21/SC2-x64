#pragma once
#include "custom_ai_load.h"
#include "../customaisave_fixture.h"

namespace customaisave {
using customaidefs::Byte;
using customaidefs::self;
using customaiload::RawMap;
static U owner;
static Values Settings(U map) {
    Values result;
    U end=Field(map+4);
    for (U n=Field(end);n!=end;n=customaidefs::OriginalDefs::Next(n,end))
        result.emplace(Read(n+12),Read(n+40));
    Check(result.size()==Field(map+8));
    return result;
}
static void Player(U p) {
    Record(Field(p+0x10),Field(p+0x1c),Field(p+0x20),Field(p+0x24),Byte(p+0x28),Byte(p+0x29),
           Byte(p+0x2a),Byte(p+0x2b),Byte(p+0x34),Byte(p+0x35),Read(p+0x40),Read(p+0x78),Settings(p+0x94));
}
static U __cdecl MissingPalette(const char* path,U) {
    Check(!std::strcmp(path,"/lua/common/GameColors.lua"));Palette();return 0;
}
static U __thiscall Value(U session) { Check(session==owner);return U(SessionValue()); }
static void __thiscall MarkSlot(U session,U id) { Check(session==owner);Mark(id); }
static U __stdcall AddPlayer(U session,U p,U* out) {
    Check(session==owner && out);
    Player(p);
    Byte(p+0x35)=3;
    *out=0x100;
    return Add();
}
static void __thiscall SubmitPlayer(U session,U p,U id) {
    Check(session==owner);Player(p);Submit(id);
}
struct Session : customaiload::Session {
    U table[31]{};
    static constexpr U groups=0x18f7044;
    Session(Trial t,bool opening=false) {
        owner=P(this);
        prefix[0]=P(table);
        table[30]=P(reinterpret_cast<void*>(Value));
        Byte(owner+0x298)=1;
        Field(owner+0x1d0)=t.Local();
        Field(owner+0x1d4+0x10)=~0u;
        Byte(P(&game)+0x80)=static_cast<unsigned char>(t.Limit());
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair pair{t.Key(j),{}};
            U data=P(&pair.data);
            customaiload::Populate(data,100+j,t.PlayerSlot(j),t.Difficulty(j),opening?
                (t.Settings()?t.Config():Values{}):Values{{"old","discarded"}});
            Byte(data+0x35)=static_cast<unsigned char>(t.Group(j));
            Byte(data+0x2b)=t.Inactive(j);
            Field(data+0x1c)=j;
            U result[2]{};
            Call(0xadd560,{P(&game)+0x18,0,0,0,P(result)},{P(&pair)});
            Check(result[0] && (result[1]&255));
        }
        Call(0xc81990,{},{groups});
        U id=0;
        U flags=Call(0xc819f0,{},{groups,P(&id)});
        for (auto* name:names) {
            S key{};key.capacity=15;Set(P(&key),name);
            Byte(Call(0x936730,{0,P(&key)},{flags}))=0;
            Call(0x4034a0,{0,P(&key)});
        }
    }
    ~Session() { Call(0xc81ad0,{groups});owner=0; }
};
struct Original : customaidefs::OriginalDefs {
    Original() {
        HookJump(0xa31570,reinterpret_cast<void*>(Random));
        HookJump(0x503090,reinterpret_cast<void*>(MissingPalette));
        HookJump(0xad6010,reinterpret_cast<void*>(MarkSlot));
        HookJump(0xad5dd0,reinterpret_cast<void*>(AddPlayer));
        HookJump(0xad65f0,reinterpret_cast<void*>(SubmitPlayer));
    }
    void SetSettings(const Values& values) {
        auto& map=*reinterpret_cast<RawMap*>(self+0x8c);
        sti32::strings::Drop(map,0);
        sti32::strings::Init(map,0);
        for (auto& kv:values) sti32::strings::Insert(map,kv,true);
    }
    void Test(Trial t) {
        Session session(t);
        Setup(t);
        SetSettings({{"keep","until success"}});
        Field(self+0x88)=U(t.Slot());
        if (t.UseSettings()) {
            RawMap map{};
            sti32::strings::Init(map,0);
            for (auto& pair:t.Config()) sti32::strings::Insert(map,pair,true);
            Call(0xc338f0,{},{self,map.proxy,map.head,map.count});
        } else Call(0xc347e0,{},{self,U(t.Level())});
        Call(0xc33c30);
        Map(Settings(self+0x8c));
        Check(!vm.Top());
    }
};
} // namespace customaisave