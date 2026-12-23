#include "frontend_scene.h"
#include "blueprint.h"
#include "../replaymanager_fixture.h"
#include <shellapi.h>

namespace replaymanager {
using frontend32::Byte;
using frontend32::Word;
using Text=stats32::Text;
constexpr U menu=0x18f7344;
static U actions[2],session;
static void __stdcall Message(const char* text,const char* label,U a,const char* alt,U b,
                              U third,U c,U tutorial,U wait,U pause) {
    Check(!third && !c && !tutorial && !wait && pause==1);
    actions[0]=a;
    actions[1]=b;
    Check((!a || a==0xc8c090 || a==0xc8c0a0 || a==0xc8c0b0) && (!b || b==0xc8c0b0));
    Dialog(text,label,alt,a,b);
}
static void __stdcall Hide(U show) { Check(!show);Hidden(); }
static void __thiscall Close(U self,U show) { Check(self==menu && !show);Closed(); }
static void __stdcall Populate(U self) { Check(self==menu);Refresh(); }
static int __stdcall Info(const wchar_t* name,U how,WIN32_FILE_ATTRIBUTE_DATA*) {
    Check(!how);
    return Stat(std::string(name,name+std::wcslen(name)).c_str());
}
static int __stdcall Shell(SHFILEOPSTRUCTW* request) {
    Check(!request->hwnd && !request->pTo);
    return Remove(request->wFunc,request->pFrom,request->fFlags);
}
static int __stdcall Copy(const wchar_t* from,const wchar_t* to,int fail) {
    return Duplicate(from,to,fail!=0);
}
static Text* __cdecl Error(Text* value) { stats32::Init(*value,error);return value; }
static void __cdecl Log(const char* fmt,const char* value) {
    char text[256];
    std::snprintf(text,sizeof text,fmt,value);
    Warning(text);
}
static U* __cdecl TryOpen(U* out,const char* path) {
    *out=Read(path)?P(&session):0;
    return out;
}
static void __cdecl BeginLaunch(U value) { Check(value==P(&session));Launch(); }
static U __thiscall Root(Text* out) { stats32::Init(*out,root);return P(out); }
static U __cdecl Current(Text* out) { stats32::Init(*out,Profile());return P(out); }
extern "C" __attribute__((used)) U __cdecl ManagerExtension(Text* out) {
    stats32::Init(*out,Extension());return P(out);
}
static __attribute__((naked)) void Suffix() {
    asm volatile("pushl %eax;call _ManagerExtension;addl $4,%esp;ret");
}
static U __thiscall Owner(U* out,U self) {
    Check(SignedIn() && self==Word(0x18f207c));
    Text value{};
    stats32::Init(value,Account());
    Check(value.capacity>=16);
    *out=P(value.c_str());
    return P(out);
}

struct Original {
    script32::State vm;
    U owner[0x360/4]{};
    Original() {
        frontend32::Prepare();
        frontend32::localize=Local;
        Word(0x18ca654)=P(vm.wrapper);
        HookJump(0xc88080,reinterpret_cast<void*>(Message));
        HookJump(0xc87f20,reinterpret_cast<void*>(Hide));
        HookJump(0xc89e70,reinterpret_cast<void*>(Close));
        HookJump(0xc8af60,reinterpret_cast<void*>(Populate));
        HookJump(0x523a70,reinterpret_cast<void*>(Error));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        HookJump(0xa74540,reinterpret_cast<void*>(TryOpen));
        HookJump(0xa82a20,reinterpret_cast<void*>(BeginLaunch));
        HookJump(0xacc050,reinterpret_cast<void*>(Root));
        HookJump(0xacc100,reinterpret_cast<void*>(Suffix));
        HookJump(0xac7a30,reinterpret_cast<void*>(Current));
        HookJump(0xb03040,reinterpret_cast<void*>(Owner));
        SetImport(0x10c554c,reinterpret_cast<void*>(Info));
        SetImport(0x10c561c,reinterpret_cast<void*>(Shell));
        SetImport(0x10c54a4,reinterpret_cast<void*>(Copy));
        stats32::Init(*reinterpret_cast<Text*>(menu+8),"");
    }
    ~Original() {
        stats32::Take(*reinterpret_cast<Text*>(menu+8));
        Word(0x18ca654)=Word(0x18f207c)=0;
    }
    void Begin() {
        Word(0x18f207c)=i%5?P(owner):0;
        Byte(P(owner)+0x359)=SignedIn();
        blueprint32::Run(vm,script);
    }
    void Invoke(U entry,const char* name) {
        Text value{};
        stats32::Init(value,name);
        if (entry==0xc8aca0) Call(entry,{},{P(&value)});
        else Call(entry,{0,P(&value)});
        stats32::Take(value);
    }
    void Save(const char* name) { Invoke(0xc8a1b0,name); }
    void Load(const char* name) { Invoke(0xc8a8a0,name); }
    void Delete(const char* name) { Invoke(0xc8aca0,name); }
    void Finished(bool ok) { Call(0xc8c0c0,{},{U(ok)}); }
    void Reply(U n) {
        U fn=actions[n];
        actions[0]=actions[1]=0;
        if (fn) Call(fn);
        auto* text=reinterpret_cast<Text*>(Call(0xc89c80));
        std::printf(" pending[%s]",text->c_str());
    }
    void Dump() {
        Check(!vm.Top());
        std::printf(" %s\n",blueprint32::Result(vm).c_str());
    }
};
} // namespace replaymanager
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return replaymanager::Run<replaymanager::Original>(argc,argv);
}
