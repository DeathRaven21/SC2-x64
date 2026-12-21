#pragma once
#include "console_args.h"
#include "console_output.h"
#include "lua_stack.h"

namespace console32 {

struct Command {
    U vt=0;
    const char* name=nullptr;
    const char* help=nullptr;
    U value=0;
    U rest[6]{};
};
static_assert(sizeof(Command)==40);

inline int __cdecl IgnoreExit(void*) { return 0; }
inline void SetupCommands() {
    PrepareOutput();
    luastack32::PrepareStack();
    HookJump(0xefdfec,reinterpret_cast<void*>(IgnoreExit));
    Call(0x417a30);
    Call(0x420030);
}
inline void FinishCommands() {
    Call(0x40f3d0,{0,0,0,0,0x18cc9a4});
    Call(0x4200f0);
}
inline Command* FindCommand(const char* s) {
    return reinterpret_cast<Command*>(Call(0x4212a0,{0,0,P(s)}));
}
inline void MakeCommand(Command& c,const char* name,const char* help,U fn) {
    Call(0x422510,{P(name),P(help),0,0,P(&c)},{fn});
}
inline void MakeAlias(Command& c,const char* name,const char* help,const char* target) {
    Call(0x422550,{0,P(help)},{P(&c),P(name),P(target)});
}
inline void Destroy(Command& c,U entry=0x4224f0) {
    if (c.vt==0x133bb80) Call(0x4034a0,{0,P(&c.value)});
    Call(entry,{0,0,0,0,P(&c)});
}
inline void ExecuteCommand(const char* text) { Call(0x420dc0,{0,P(text)}); }

} // namespace console32
