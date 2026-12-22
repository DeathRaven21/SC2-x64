#pragma once
#include "gsm_game.h"
#include "gsm_message.h"
#include <windows.h>

// Real original adapter storage, maps and dispatcher with synthetic provider
// constructors. No connector or platform service is opened by this host.
namespace gsmadapter32 {
using gsmplayer::U;
using gsmplayer::Check;
using bvser32::Word;
constexpr U link=0x18f2060;
inline U& Field(U offset) { return Word(link+offset); }
inline unsigned char& B(U address) { return *reinterpret_cast<unsigned char*>(address); }
inline U __stdcall Make(U self) { return self; }
inline void __stdcall Release(U) {}
inline void __cdecl Log(const char*,...) {}
inline void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xaff2c0,reinterpret_cast<void*>(Make));
    HookJump(0xaffac0,reinterpret_cast<void*>(Release));
    HookJump(0xaf6730,reinterpret_cast<void*>(Make));
    HookJump(0xaf6800,reinterpret_cast<void*>(Release));
}
struct Adapter {
    Adapter() {
        Call(0x108eb70);
        Check(Field(0)==0x13a21bc && Field(4)==link+4 && Field(8)==link+4);
        Check(Field(0x1c) && !Field(0x20));
        Field(0xc)=Field(0x10)=0;
    }
    ~Adapter() {
        Call(0xae5430,{0,0,0,0,0,link});
        Call(0xae55b0,{0,0,0,0,0,link});
        Call(0x10bedd0);
    }
    static void SetPeer(U id,U peer) {
        U pair[]={id,peer},out[2]{};
        Check(Call(0xaf14b0,{link+0x48},{P(out),P(pair)})==P(out));
        Check(out[0] && (out[1]&255));
    }
    static void Dispatch(gsmplayer::Message& message,U peer) {
        Call(0xaea440,{0,link},{P(&message),peer?peer+4:0});
    }
};
} // namespace gsmadapter32
