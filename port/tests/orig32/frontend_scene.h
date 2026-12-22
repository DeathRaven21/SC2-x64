#pragma once
#include "bvser.h"
#include "statvalues.h"
#include "../mainmenu_fixture.h"

namespace frontend32 {
using mainmenu::U;
using mainmenu::Check;
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Control {
    U data[0x200/4]{};
    stats32::Text& Name() { return *reinterpret_cast<stats32::Text*>(data+22); }
    U Address() { return P(data); }
    unsigned char& Flag(U off) { return Byte(Address()+off); }
    Control() { Name().capacity=15; }
    void Init(const char* key) {
        stats32::Take(Name());
        stats32::Init(Name(),key);
    }
    ~Control() { stats32::Take(Name()); }
    Control(const Control&)=delete;
    Control& operator=(const Control&)=delete;
};
struct Scene {
    U data[0x44/4]{},items[256]{};
    U Address() { return P(data); }
    unsigned char& Visible() { return Byte(Address()+0x24); }
    unsigned char& Active() { return Byte(Address()+0x25); }
    void Reset(bool visible,bool active) {
        data[2]=data[3]=P(items);
        data[4]=P(items+256);
        Visible()=visible;
        Active()=active;
    }
    void Add(Control& c) {
        Check(data[3]<data[4]);
        Word(data[3])=c.Address();
        data[3]+=4;
    }
};
inline U __stdcall Resolve(stats32::Text* text,const char* name,const char* suffix) {
    Check(!*suffix);
    stats32::Init(*text,name);
    return P(text);
}
inline void __stdcall Remove(const char* alias) { mainmenu::Remove(alias); }
inline void __fastcall Drop(U,const char* name) { mainmenu::Drop(name); }
inline void (*registration)(const char*,U);
extern "C" __attribute__((used)) inline void __cdecl AddFrontendAction(const char* name,U f) {
    registration(name,f);
}
static __attribute__((naked)) void Bind() {
    asm volatile("pushl 4(%esp);pushl %edi;call _AddFrontendAction;addl $8,%esp;ret $4");
}
inline void (*focus)(U);
extern "C" __attribute__((used)) inline void __cdecl FocusFrontendControl(U p) { focus(p); }
static __attribute__((naked)) void Focus() {
    asm volatile("pushl %esi;call _FocusFrontendControl;addl $4,%esp;ret");
}
inline void (*refresh)(U);
extern "C" __attribute__((used)) inline void __cdecl RefreshFrontendControl(U p) { refresh(p); }
static __attribute__((naked)) void Refresh() {
    asm volatile("pushl %eax;call _RefreshFrontendControl;addl $4,%esp;ret");
}
inline std::string (*localize)(const char*,const char*);
extern "C" __attribute__((used)) inline U __cdecl LookupFrontendText(const char* table,const char* key,
                                                                    stats32::Text* text) {
    stats32::Init(*text,localize(table,key).c_str());
    return P(text);
}
static __attribute__((naked)) void Localized() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _LookupFrontendText;addl $12,%esp;ret $4");
}
inline void Prepare() {
    bvser32::Redirect();
    HookJump(0xb27830,reinterpret_cast<void*>(Resolve));
    HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
    HookJump(0xb27110,reinterpret_cast<void*>(Bind));
    HookJump(0xb27250,reinterpret_cast<void*>(Drop));
    HookJump(0xb28320,reinterpret_cast<void*>(Focus));
    HookJump(0xb10000,reinterpret_cast<void*>(Refresh));
    HookJump(0xb27a70,reinterpret_cast<void*>(Localized));
}
inline bool Dispatch(U handler,Control& source,U* event,const char* argument) {
    stats32::Text arg{};
    stats32::Init(arg,argument);
    U words[9]{source.Address(),P(event)};
    std::memcpy(words+2,&arg,sizeof arg);
    auto value=Call(handler,{},{words[0],words[1],words[2],words[3],words[4],
                                words[5],words[6],words[7],words[8]})&255;
    Check(value<2);
    return value;
}
} // namespace frontend32
