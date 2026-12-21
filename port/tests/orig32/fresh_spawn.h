#pragma once
#include "fresh_game.h"
#include "rule_entities.h"
#include "sim_spawn.h"
#include "entity_spawn.h"
#include "unit_economy_lua.h"
#include "unit_command.h"
#include "client32.h"
#include "../freshproduction_fixture.h"

namespace freshproduction {
static bool __thiscall FileInfo(U,const char* path,U) {
    return !std::strcmp(path,"/class.lua");
}
extern "C" {
U freshWrapper;
__attribute__((used)) U __cdecl LoadFreshScript(const char* path,U env) {
    if (!std::strcmp(path,"/lua/RuleInit.lua")) return runtime32::Load(path,env);
    attached=freshWrapper;
    if (!std::strcmp(path,"/lua/common/TerrainTypes.lua")) {
        Verify(env!=0);
        blueprint32::Set(State(attached),reinterpret_cast<U*>(env),"terrain");
        Run(std::string("terrain.")+terrain);
        return 1;
    }
    if (!std::strcmp(path,"/lua/simInit.lua")) {
        U methods[5]{};
        Call(0x500cb0,{0,0,0,0,attached},{0x1577d24,P(methods)});
        blueprint32::Set(State(attached),methods,"unit_methods");
        blueprint32::Release(methods);
    }
    return Load(path,env);
}
}
static __attribute__((naked)) void Script() {
    asm volatile("movl %ecx,_freshWrapper\n\tjmp _LoadFreshScript");
}

static unsigned char originalName[5];
static void Prepare() {
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bvser32::Redirect();
    spatial32::Prepare();
    for (U f:{0x409980,0x409ab0,0x763d10,0x4fbff0}) Call(f);
    bind32::Entities();
    bind32::Install({});
    bind32::CategoryBindings();
    Call(0x106a160);Call(0x106a170);
    for (U fn:{0x1068c00,0x1068c10,0x1068c30,0x1068c50,0x1068c70,0x106a330}) Call(fn);
    Call(0xb5ec70);
    brainlife32::Register(true);
    Call(0x1065f10);
    platoon32::Register();
    Call(0x107eb90);
    Verify(Call(0x84a9a0)==0x1577dcc);
    Call(0x107ed30);
    HookJump(0x539a60,reinterpret_cast<void*>(GetPalette));
    HookJump(0xeff37c,reinterpret_cast<void*>(&std::atoi));
    for (U f:{0x1070280,0x1078270,0x1078290,0x106f500}) Call(f);
    for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x106e400,0x106e430,0x1074bb0,0x1098220,
              0x1075b10,0x1075b70,0x1075bc0,0x1075c10,0x1075c40,0x71b1d0}) Call(f);
    for (U f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,
              0x107cc90,0x107ccb0,0x107d410}) Call(f);
    // bind32::Entities already registered the float and transform descriptors.
    unit32::RegisterUnits(false,true,false);
    Call(0x106be30);
    for (U f=0x107b3a0;f<=0x107b3d0;f+=16) Call(f);
    for (U f=0x107b6c0;f<=0x107b830;f+=16) Call(f);
    Call(0x107d6f0);Call(0x107fdf0);Call(0xb661b0);
    Word(0x18d3b54)=0xff800000;
    // Motion constants shared with the isolated factoryair driver.
    for (U f:{0x1098040,0x1098090,0x107ab40,0x107a7d0,0x107a830,0x107a890,0x107a8f0}) Call(f);
    StartServices(true);
    for (U f:{0x106dd50,0x106ddd0,0x1070d10,0x1070d90,0x1076cc0,0x1076d40,0x1076dc0,
              0x1076e40,0x1076ec0,0x1076f40,0x1078050,0x1079cf0,0x1079d70,0x1079df0,
              0x107a470,0x107aa40,0x107aac0,0x107d940,0x107e210,0x107e290,0x107e310,
              0x107e390,0x107e7d0,0x107fc00,0x107fc80}) Call(f);
    clients::Init();
    HookJump(0x503090,reinterpret_cast<void*>(Script));
}

static void FinishSpawn() {
    for (U f:{0x10b1be0,0x10b1b70,0x10b0e30,0x10b07d0,0x10b0760,0x10b06f0,0x10b0680,
              0x10af9e0,0x10ae850,0x10ae7e0,0x10ae510,0x10adcd0,0x10adc60,0x10adbf0,
              0x10ac8f0,0x10ab880,0x10ab810,0x10ab7a0,0x10ab730,0x10ab6c0,0x10ab650,
              0x10a8470,0x10a8400,0x10a5b30,0x10a5ac0}) Call(f);
    FinishServices();
    Call(0x109b920);
    Call(0x10af870);
    entitytest::Shutdown();
}
} // namespace freshproduction
