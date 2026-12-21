#pragma once
#include "entity_spawn.h"
#include "unit_types.h"
#include "../entityclass_fixture.h"

namespace entityclass {
using namespace spawn32;
static U disk[23],obj,vt[6];
static bool __thiscall GetInfo(U self,const char* name,U meta) {
    Check(self==P(&obj) && !meta);
    return Info(name);
}
static void __cdecl Log(const char* fmt,...) {
    char text[512];
    va_list args;
    va_start(args,fmt);std::vsnprintf(text,sizeof text,fmt,args);va_end(args);
    Warning(text);
}

inline void Prepare(bool projectiles=false) {
    taskcounts32::Prepare();
    bvser32::Redirect();
    spatial32::Prepare();
    for (U f:{0x409980,0x409ab0,0x763d10,0x4fbff0}) Call(f);
    if (projectiles) Call(0x78dfd0);
    unit32::Register();
    for (U f:{0x1069070,0x1069090,0x10690b0,0x10690d0,0x10690f0,0x1069120,
              0x10691c0,0x10691e0,0x1069200,0x1069220,0x1069240,0x1069260,0x1069290}) Call(f);
    for (U f:{0xb5ec70,0x1066240,0x10662a0,0x10662b0}) Call(f);
    for (U f:{0x153659c,0x1539c60,0x15377c0,0x1537a78}) Check(bvser32::Lookup(f));
    Check(Call(0x6acd40)==0x1577d24);
    Check(Call(0x768800)==0x1577d9c);
    Check(Call(0x768820)==0x1577da4);
    for (U f:{0x1070280,0x1078270,0x1078290,0x106f500}) Call(f);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    Word(0x18ca488)=P(disk);disk[22]=P(&obj);obj=P(vt);
    vt[5]=P(reinterpret_cast<void*>(GetInfo));
}

} // namespace entityclass
