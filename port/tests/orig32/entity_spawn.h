#pragma once
#include "unit_runtime.h"
#include "weapon_script.h"
#include "spatial_entities.h"
#include <cstdarg>

namespace spawn32 {
using U=std::uint32_t;
using bvser32::Word;
inline int __cdecl Format(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
inline void Prepare() {
    weaponvm::Prepare();
    spatial32::Prepare();
    HookJump(0xf21edc,reinterpret_cast<void*>(Format));
}
inline void SetText(U p,const char* text) {
    Word(p+24)=15;
    Call(0x405770,{0,p},{P(text),U(std::strlen(text))});
}
inline const char* Text(U p) {
    return reinterpret_cast<const char*>(Word(p+24)<16?p+4:Word(p+4));
}

// A small simulation with the original task stage, spatial index, entity
// database and Lua state. The army pointers are only compared, never called.
struct World {
    script32::State vm;
    spatial32::Space space{32,32};
    U data[0xc00/4]{},database[20]{},army[2]{},armies[2]{P(army),P(army+1)};
    U sim=P(data),head=sim+0xae8,db=P(database),stage=sim+0x958;
    World() {
        Call(0x76cb10,{},{db});
        Call(0x408d00,{stage});
        Word(head)=Word(head+4)=head;
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x928)=P(&space);
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+2);
        Word(sim+0x9cc)=db;
    }
    U Allocate(U prefix) {
        U id=0;
        Call(0x76cd60,{},{db,P(&id),prefix});
        return id;
    }
    U Find(U id) const { return Call(0x76ce10,{0,0,0,0,db},{id}); }
    ~World() {
        Call(0x408d40,{},{stage});
        Call(0x76cc90,{},{db});
    }
};
} // namespace spawn32
