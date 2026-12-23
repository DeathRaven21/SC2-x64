#pragma once
#include "script_state.h"
#include "statvalues.h"

namespace frame32 {
using U=std::uint32_t;
inline U data[29]{};
inline U __cdecl Get() { return P(data); }

// The preferences object has an empty path and uses only its data VM.
struct Prefs {
    Prefs() {
        HookJump(0xaca9b0,reinterpret_cast<void*>(Get));
        if (Call(0xac7f90,{},{Get()})!=Get()) std::abort();
    }
    ~Prefs() {
        Call(0xac8020,{0,Get()});
        Call(0xac7f80,{0,Get()});
    }
    int Read(U method,const char* key,int fallback) {
        stats32::Text text{};
        stats32::Init(text,key);
        auto value=Call(method,{0,Get()},{P(&text),U(fallback)});
        stats32::Take(text);
        return int(value);
    }
    int ReadInt(const char* key,int fallback) { return Read(0xac81f0,key,fallback); }
    bool ReadBool(const char* key,bool fallback) { return Read(0xac8110,key,fallback)&255; }
};
} // namespace frame32
