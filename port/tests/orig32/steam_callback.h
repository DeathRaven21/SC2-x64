#pragma once
#include "game_finder.h"
#include "../steamcallback_fixture.h"

namespace steamcallback32 {
using namespace steamcallback;
using gamefinder32::Word;
using gamefinder32::B;
inline U platform=0;
constexpr U offsets[7]={0x260,0x280,0x294,0x2a8,0x2c8,0x2e8,0x308};
inline U Callback(Slot s) { return platform+offsets[s]; }
inline void Trace(U cb,Id request,bool active) {
    U size=Call(Word(Word(cb)+8),{0,cb});
    Watch(Word(cb+8),size,!!(B(cb+4)&2),request,active);
}
inline void __cdecl Register(U cb,U code) {
    Check(!(B(cb+4)&1));
    B(cb+4)|=1;
    Word(cb+8)=code;
    Trace(cb,0,true);
}
inline void __cdecl Unregister(U cb) {
    Check(B(cb+4)&1);
    Trace(cb,0,false);
    B(cb+4)&=~1;
}
inline void __cdecl RegisterResult(U cb,Id id) { Trace(cb,id,true); }
inline void __cdecl UnregisterResult(U cb,Id id) { Trace(cb,id,false); }
inline void __stdcall Accepted(Id sender,Id lobby) { Dispatch('I',lobby,sender); }
inline void __stdcall Entered(U failure,Id lobby) { Dispatch('E',lobby,failure); }
inline void __stdcall Created(U host,U result,Id lobby) { Check(host==platform);Dispatch('C',lobby,result); }
inline void Prepare() {
    asyncnetwork32::Prepare();
    SetImport(0x10c5b18,reinterpret_cast<void*>(RegisterResult));
    SetImport(0x10c5b1c,reinterpret_cast<void*>(UnregisterResult));
    SetImport(0x10c5b34,reinterpret_cast<void*>(Register));
    SetImport(0x10c5b38,reinterpret_cast<void*>(Unregister));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gamefinder32::Log));
    HookJump(0xb02290,reinterpret_cast<void*>(Accepted));
    HookJump(0xaffe60,reinterpret_cast<void*>(Entered));
    HookJump(0xb023c0,reinterpret_cast<void*>(Created));
}
} // namespace steamcallback32
