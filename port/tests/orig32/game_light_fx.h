#pragma once
#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "vector_unwind.h"
#include "../gamelightfx_fixture.h"
#include <cwchar>

namespace gamelightfx {
using bvser32::Word;
constexpr U object=0x18f7468,sequence=0x18f74b0,provider=0x12345678;
static U state,symbol;
static U __cdecl GetState() { return state; }
static U __cdecl Command(const char* name,U arg) {
    Check(!std::strcmp(name,"/disable_lightfx") && !arg);
    return Disabled();
}
// All provider operations are private recording functions. No library or
// device API is reached by the original code.
static U __stdcall FakeOpen(const wchar_t* name) {
    Check(!std::wcscmp(name,L"LightFX.dll"));
    symbol=0;
    return Open()?provider:0;
}
static U __stdcall FakeClose(U handle) {
    Check(handle==provider);
    Close();
    return 1;
}
static U __stdcall FakeSymbol(U handle,const char* name) {
    static const char* names[]={"LFX_Initialize","LFX_Release","LFX_Reset","LFX_Update",
        "LFX_GetNumLights","LFX_Light","LFX_SetLightColor","LFX_GetLightColor","LFX_GetLightDescription"};
    Check(handle==provider && symbol<9 && !std::strcmp(name,names[symbol]));
    switch (symbol++) {
    case 0:return P(reinterpret_cast<void*>(Initialize));
    case 1:return P(reinterpret_cast<void*>(Release));
    case 2:return P(reinterpret_cast<void*>(Reset));
    case 3:return P(reinterpret_cast<void*>(Update));
    case 5:return P(reinterpret_cast<void*>(Light));
    default:return 0;
    }
}
struct Original {
    script32::State vm;
    Original() { state=P(vm.wrapper); Eval(setup); }
    void Eval(const char* code) { Check(!vm.Run(code,"@lightfx") && !vm.Top()); }
    void Begin() {
        std::memset(reinterpret_cast<void*>(object),0,0x74);
        Check(Call(0xc975e0)==object);
    }
    void End() {
        Call(0xc976f0);
        Check(!vm.Top() && !Word(object+0x34) && !Word(sequence+8) &&
              !Word(sequence+12) && !Word(sequence+16));
    }
    void Init() { Call(0xc977e0); }
    void Reset() { Call(0xc98220); }
    void Restore() { Call(0xc98230); }
    void Default(U c) { Call(0xc97bd0,{c}); }
    void Set(U c) { Call(0xc97b90,{0,0,0,0,object},{c}); }
    void Tick(float elapsed) { Call(0xc97a20,{},{Bits(elapsed)}); }
    void Stop() { Call(0xc979e0); }
    void Start(const char* name) {
        stats32::Text text{};
        stats32::Init(text,name);
        Call(0xc97c40,{0,P(&text)});
        stats32::Take(text);
    }
    void Pack(U value) {
        unsigned char c[4]{};
        Call(0xc97c00,{P(c),value});
        Color(c[0],c[1],c[2],c[3],Call(0xc97c20,{0,P(c)}));
    }
    void Dump(bool all) {
        U first=Word(sequence+8),last=Word(sequence+12);
        State(Word(object+0x28)&255,Word(object+0x2c),Word(object+0x30),Word(sequence),
              Word(sequence+20)&255,Word(sequence+24),Word(sequence+28),Word(sequence+32),
              (last-first)/8);
        if (all) for (U p=first;p!=last;p+=8) Item(Word(p),Word(p+4));
        Check(!vm.Top());
    }
};
struct Environment {
    script32::Runtime runtime;
    Environment() {
        bvser32::Redirect();
        stats32::PrepareValues(true);
        SetImport(0x10c54cc,reinterpret_cast<void*>(FakeOpen));
        SetImport(0x10c54c8,reinterpret_cast<void*>(FakeSymbol));
        SetImport(0x10c54c4,reinterpret_cast<void*>(FakeClose));
        HookJump(0x41f790,reinterpret_cast<void*>(Command));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        HookJump(0xac1100,reinterpret_cast<void*>(GetState));
        Call(0x1065f10);
        // Check the single catch-all handler through its MSVC table.
        using vector32::Read;
        U info=Read(Read(0xc977e6)+1);
        Check(Read(info)==0x19930522 && Read(info+12)==1);
        U block=Read(info+16);
        Check(Read(block+12)==1 && Read(Read(block+16)+12)==0xc979be);
    }
    ~Environment() { Call(0x109b920); }
};
} // namespace gamelightfx
