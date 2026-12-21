#pragma once
#include "blueprint.h"
#include "diskwatch_probe.h"

// Construct the original catalog with a local watch host. Replace the
// script/file boundaries before any rules instance exists. Input is always
// a synthetic script supplied by this test, never a path read from disk.
namespace runtime32 {
using namespace blueprint32;
inline U& Current() { return Word(P(OrigTlsBlock())+4); }
inline U& Control() { return Word(P(OrigTlsBlock())+0x14); }
inline U Wrapper(U rules) { return Word(rules+0x3c); }
inline U State(U rules) { return Word(Wrapper(rules)+0x1c); }
inline void Run(U rules,const std::string& code) {
    U state=State(rules);
    U top=Call(0x41f670,{},{state});
    if (!script32::Run(state,code.c_str(),"@fixture") && Call(0x41f670,{},{state})==top) return;
    std::fprintf(stderr,"rule runtime: %s\n",reinterpret_cast<char*>(Call(0x41b060,{},{state,U(-1)})));
    std::abort();
}
inline const char* __thiscall TypeName(void* type,void*) {
    if (P(type)==0x1535524) return "class Moho::RRuleGameRules";
    return blueprint32::TypeName(type,nullptr);
}
inline unsigned loads=0,evictions=0,expectedControl=0;
inline std::string source;
inline U __cdecl Load(const char* path,U env) {
    Check(Current() && Control()==expectedControl && !env && std::strcmp(path,"/lua/RuleInit.lua")==0);
    Run(Current(),"dofile=nil loadfile=nil __blueprints={}");
    Run(Current(),source);
    ++loads;
    return 1;
}
inline void __cdecl Evict(const char* path) {
    Check(!Current() && !Control() && std::strcmp(path,"/gamedata/bp.scd")==0);
    ++evictions;
}
inline void* __stdcall Begin(void* scope,const stats32::Text* format) {
    Check(!std::strcmp(format->c_str(),"MEM: %i bytes RULE"));
    return scope;
}
inline void __cdecl End(void*) {}
inline void Install() {
    Check(OrigTlsBlock() && !Current() && !Control());
    watch32::Install();
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    HookJump(0x503090,reinterpret_cast<void*>(Load));
    HookJump(0x475380,reinterpret_cast<void*>(Evict));
    HookJump(0x4062e0,reinterpret_cast<void*>(Begin));
    HookJump(0x406340,reinterpret_cast<void*>(End));
    Call(0x1066540);
}
inline U Make(const std::string& script,const std::string& mods={},U control=0) {
    reftest::Text text;
    text.assign(mods.c_str(),mods.size());
    source=script;
    expectedControl=control;
    auto n=loads;
    auto rules=Call(0x5ace90,{},{P(&text),control});
    Check(rules && Word(rules)==0x135e86c && Word(rules+4)==0x135e950);
    Check(!watch32::Empty() && !Current() && !Control() && loads==n+1 && loads==evictions);
    return rules;
}
inline void Drop(U rules) {
    Call(0x5b38b0,{0,rules},{1});
    Check(watch32::Empty() && !Word(Call(0x5d62d0)+0x24));
}
}
