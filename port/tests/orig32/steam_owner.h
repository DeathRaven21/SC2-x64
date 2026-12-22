#pragma once
#include "steam_callback.h"
#include "../steamowner_fixture.h"
#include <cwchar>

namespace steamowner32 {
using namespace steamowner;
using gamefinder32::Func;
using gamefinder32::Word;
using gamefinder32::B;
using steamcallback32::platform;
inline Trial* t=nullptr;
inline U users[3]{},account=P(users),friends[22]{},list=P(friends),
    apps[7]{},installed=P(apps),stats[30]{},profile=P(stats),
    client[22]{},provider=P(client),match[28]{},games=P(match);
inline std::vector<void*> children;
inline Id __cdecl Ticks() { return t->Ticks(); }
inline bool __cdecl Init() { return t->Init(); }
inline U __cdecl Users() { return P(&account); }
inline U __cdecl Friends() { return P(&list); }
inline U __cdecl Match() { return P(&games); }
inline U __cdecl Apps() { return P(&installed); }
inline U __cdecl UserStats() { return P(&profile); }
inline U __cdecl Client() { return P(&provider); }
inline void __cdecl Shutdown() { Trial::Shutdown(); }
inline bool __thiscall Subscribed(void*) { return t->Subscription(); }
inline bool __thiscall HasApp(void*,U app) { return t->Installed(app); }
inline void __thiscall Denied(void*,U active) { Trial::Denied(active!=0); }
inline Id __thiscall Players(void*) { return t->Players(); }
inline void __thiscall Warning(void*,void(*hook)(int,const char*)) { Trial::Warning(hook); }
inline void __thiscall Leave(void*,Id id) { Trial::Leave(id); }
inline Id* __thiscall UserId(void*,Id* out) { *out=t->User();return out; }
inline const char* __thiscall Name(void*,Id id) {
    static std::string result;
    result=t->Name(id);
    return result.c_str();
}
inline bool __thiscall Played(void*,Id id,void* out) {
    Id lobby=0;
    bool played=t->Played(id,lobby);
    std::memcpy(static_cast<char*>(out)+16,&lobby,8);
    return played;
}
inline bool __cdecl Option(const char* key,U count) {
    Check(!count && !std::strcmp(key,"/steammonitor"));
    return t->Monitor();
}
inline void __thiscall Voice(void*) { Trial::Voice(); }
inline U __stdcall Stats(void* out) { children.push_back(out);Trial::Stats();return P(out); }
inline U __stdcall Achievements(void* out) { children.push_back(out);Trial::Achievements();return P(out); }
inline U __stdcall Boards(void* out) { children.push_back(out);Trial::Boards();return P(out); }
inline U __stdcall Directory(U size,wchar_t* text) {
    Check(size==260);
    std::wcscpy(text,Trial::Directory());
    return U(std::wcslen(text));
}
inline U __cdecl Widen(U out,const char* text) {
    std::string s(text);
    std::wstring w(s.begin(),s.end());
    auto* wide=static_cast<wchar_t*>(std::calloc(w.size()+1,sizeof(wchar_t)));
    std::wcscpy(wide,w.c_str());
    Word(out+4)=P(wide);
    Word(out+20)=Word(out+24)=U(w.size());
    return out;
}
inline int __stdcall Dialog(U owner,const wchar_t* text,const wchar_t* title,U flags) {
    Check(owner==0 && flags==16);
    std::wstring a=text,b=title;
    Trial::Error(std::string(a.begin(),a.end()).c_str(),std::string(b.begin(),b.end()).c_str());
    return 1;
}
inline void Prepare() {
    asyncnetwork32::Prepare();
    SetImport(0x10c5370,reinterpret_cast<void*>(Directory));
    SetImport(0x10c58d0,reinterpret_cast<void*>(Dialog));
    SetImport(0x10c5b0c,reinterpret_cast<void*>(Shutdown));
    SetImport(0x10c5b10,reinterpret_cast<void*>(Client));
    SetImport(0x10c5b14,reinterpret_cast<void*>(UserStats));
    SetImport(0x10c5b18,reinterpret_cast<void*>(steamcallback32::RegisterResult));
    SetImport(0x10c5b1c,reinterpret_cast<void*>(steamcallback32::UnregisterResult));
    SetImport(0x10c5b20,reinterpret_cast<void*>(Friends));
    SetImport(0x10c5b24,reinterpret_cast<void*>(Init));
    SetImport(0x10c5b28,reinterpret_cast<void*>(Match));
    SetImport(0x10c5b2c,reinterpret_cast<void*>(Apps));
    SetImport(0x10c5b30,reinterpret_cast<void*>(Users));
    SetImport(0x10c5b34,reinterpret_cast<void*>(steamcallback32::Register));
    SetImport(0x10c5b38,reinterpret_cast<void*>(steamcallback32::Unregister));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(gamefinder32::Log));
    HookJump(0xf21edc,reinterpret_cast<void*>(gamefinder32::Print));
    HookJump(0xb80460,reinterpret_cast<void*>(Widen));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xb058a0,reinterpret_cast<void*>(Stats));
    HookJump(0xb05fa0,reinterpret_cast<void*>(Achievements));
    HookJump(0xb06530,reinterpret_cast<void*>(Boards));
    HookJump(0xa9b510,reinterpret_cast<void*>(Voice));
    HookJump(0x41f790,reinterpret_cast<void*>(Option));
    users[2]=Func(UserId);
    friends[7]=Func(Name);
    friends[9]=Func(Played);
    apps[0]=Func(Subscribed);
    apps[6]=Func(HasApp);
    stats[19]=Func(Denied);
    stats[29]=Func(Players);
    client[21]=Func(Warning);
    match[14]=Func(Leave);
}
struct Runtime {
    alignas(8) U owner[0x660/4]{};
    explicit Runtime(Trial& trial) {
        t=&trial;
        B(0x18f2341)=0;
        Word(0x18f207c)=platform=P(owner);
        Check(Call(0xaff2c0,{},{platform})==platform);
    }
    ~Runtime() {
        Call(0xaffac0,{},{platform});
        Word(0x18f207c)=0;
        Check(!asyncnetwork32::liveEvents);
        for (void* child:children) std::free(child);
        children.clear();
    }
    void Ready(bool ready) {
        Call(ready?0xb03130:0xb03170,{0,0,0,0,platform});
        Check(Word(platform+0x340)==ready);
    }
    void Close() { Call(0xb02c30,{0,0,0,0,0,platform}); }
    void Disconnect() { Call(0xaffa70,{0,0,0,0,0,platform}); }
    void Connect() { Call(0xaff7e0,{0,0,0,0,0,platform}); }
};
} // namespace steamowner32
