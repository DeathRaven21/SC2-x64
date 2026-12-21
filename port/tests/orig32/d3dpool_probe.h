#pragma once
#include "d3dsheets_probe.h"
#include "diskwatch_probe.h"
#include "../d3dpool_fixture.h"

namespace pool {
using device_test::Ref;
using device_test::Control;
using device_test::Address;
using device_test::Retain;
using device_test::device;
using sheets::Virtual;

static U* const resources=device+0x24/4; // 0x4318e0 returns the embedded object
static U Pool(U slot,std::initializer_list<U> args={}) { return Virtual(P(resources),slot,args); }
static void Drop(Ref& ref) { Call(0x4478f0,{P(&ref)}); ref={}; }
static void __cdecl Print(const char* msg) { Log(msg); }
static void __cdecl Recompile() { Trace('H'); }
static void SetUp() {
    watch32::Install();
    sheets::Start();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Print));
    HookJump(0x4611b0,reinterpret_cast<void*>(Recompile));
}
static void Begin(bool shaders) {
    Call(0x444fb0,{},{P(resources)});
    resources[0x38/4]=P(device);
    device[0x234/4]=shaders ? 1 : 0;
    Check(!watch32::Empty());
}
static void Close() {
    Call(0x4456f0,{0,0,0,0,0,P(resources)});
    Call(0x445280,{},{P(resources)});
    Check(watch32::Empty());
    device[0x234/4]=0;
}
} // namespace pool
