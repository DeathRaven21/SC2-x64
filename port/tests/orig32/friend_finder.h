#pragma once
#include "game_finder.h"
#include "../friendfinder_fixture.h"

namespace friendfinder32 {
using namespace friendfinder;
using gamefinder32::Func;
using gamefinder32::Word;
inline Trial* trial=nullptr;
inline U friends=0,slots[10]{};
inline U __cdecl Friends() { return P(&friends); }
inline U __thiscall Count(void*,U flags) { return trial->Count(flags); }
inline Id* __thiscall Peer(void*,Id* out,U index,U flags) { *out=trial->Peer(index,flags);return out; }
inline bool __thiscall Played(void*,Id id,void* out) {
    Id game=0,lobby=0;
    bool playing=trial->Played(id,game,lobby);
    std::memcpy(out,&game,8);
    std::memcpy(static_cast<unsigned char*>(out)+16,&lobby,8);
    return playing;
}
inline const char* __thiscall Persona(void*,Id id) {
    static std::string value;
    value=trial->Name(id);
    return value.c_str();
}
inline const char* __thiscall Value(void*,Id id,const char* key) {
    static std::string value;
    value=trial->Get(id,key);
    return value.c_str();
}
inline bool __thiscall Request(void*,Id lobby) { trial->Request(lobby);return true; }
inline void __cdecl Step() { trial->Step(); }
inline void Prepare() {
    gamefinder32::Prepare();
    SetImport(0x10c5b20,reinterpret_cast<void*>(Friends));
    SetImport(0x10c5b40,reinterpret_cast<void*>(Step));
    slots[3]=Func(Count);
    slots[4]=Func(Peer);
    slots[7]=Func(Persona);
    slots[9]=Func(Played);
    friends=P(slots);
    gamefinder32::matchSlots[18]=Func(Value);
    gamefinder32::matchSlots[27]=Func(Request);
}
struct Original {
    alignas(8) U finder[0x50/4]{};
    U self=P(finder);
    explicit Original(Trial& t) {
        trial=&t;
        gamefinder32::trial=&t;
        Check(Call(0xafa960,{},{self})==self);
        Check(Word(self)==0x13a282c && Word(self+0x38) && Word(self+0x48));
    }
    ~Original() {
        Call(0xafa9f0,{0,self},{0});
        Check(!asyncnetwork32::liveEvents);
    }
    void Listen() { Call(0xafb5e0,{0,self},{Func(gamefinder32::Found)}); }
    void Search() { Call(0xafb4a0,{0,self}); }
    void Clear() { Call(0xafb420,{0,self}); }
    void Pump() { asyncnetwork32::Pump(); }
    void Show() { std::printf(" state%u.%u.%u",Word(self+0x20),Word(self+0x2c),Word(self+0x28)); }
    void Lookup(Id lobby) {
        Id out=17;
        U ok=Call(0xafb650,{0,P(&lobby),self},{P(&out)});
        std::printf(" lookup%u.%llx",ok&255,Wide(out));
    }
};
} // namespace friendfinder32
