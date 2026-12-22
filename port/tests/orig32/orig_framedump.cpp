#include "console.h"
#include "classic_locale.h"
#include "statvalues.h"
#include "../framedump_fixture.h"
#include <ctime>
#include <cwchar>

namespace framedump {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static stats32::Text& String(U at) { return *reinterpret_cast<stats32::Text*>(at); }
static int64_t __cdecl Clock(void*) { return Now(); }
static void __cdecl Fill(void* data) {
    uint64_t seconds;
    U ms;
    Sample(seconds,ms);
    std::memcpy(data,&seconds,8);
    std::memcpy(static_cast<char*>(data)+8,&ms,2);
}
static const char* __cdecl GetEnv(const char* key) {
    Check(!std::strcmp(key,"USERPROFILE"));
    return Profile();
}
static stats32::Text* __cdecl ScreenshotPath(stats32::Text* result) {
    stats32::Init(*result,Default());
    return result;
}
static void __cdecl Report(const char* fmt,...) {
    va_list args;
    va_start(args,fmt);
    char data[512]{};
    _vsnprintf(data,sizeof data-1,fmt,args);
    va_end(args);
    Text(data);
}
struct Wide {
    U refs=~0u,size=0,capacity=255;
    wchar_t contents[256]{};
    U Assign(const wchar_t* value) {
        size=U(std::wcslen(value));
        Check(size<256);
        std::memcpy(contents,value,(size+1)*2);
        return P(contents);
    }
};
static Wide args[3],chosen;
static U argIndex=0;
static bool accepted;
static U* __thiscall MakeString(U* self,const wchar_t* value,U,int) {
    Check(argIndex<3);
    *self=args[argIndex].Assign(argIndex?value:L"");
    ++argIndex;
    return self;
}
static U* __thiscall MakeDialog(U* self,U parent,const wchar_t** title,const wchar_t** start,
                                U style,U,U,U) {
    Check(!parent && style==0x80 && argIndex==3 && !std::wcscmp(*title,L"Dump frames to"));
    argIndex=0;
    accepted=Pick(*start);
    self[0x170/4]=self[0x178/4]=chosen.Assign(L"S:/test/\u03a9 \u0416");
    return self;
}
static U __thiscall ShowDialog(void*) { return accepted?0x13ec:0x13ed; }
static void __thiscall ReleaseWindow(void*) {}
static U __cdecl Precision(U value,U mask) {
    Check(value==0x20000 && mask==0x30000);
    return 0;
}
struct Original {
    Original() {
        console32::SetupCommands();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        HookJump(0xf012b6,reinterpret_cast<void*>(Clock));
        HookJump(0xf02e5c,reinterpret_cast<void*>(Fill));
        HookJump(0xf031d0,reinterpret_cast<void*>(_ctime64));
        HookJump(0xf00f47,reinterpret_cast<void*>(GetEnv));
        HookJump(0xacc150,reinterpret_cast<void*>(ScreenshotPath));
        HookJump(0x420b30,reinterpret_cast<void*>(Report));
        HookJump(0xcbef10,reinterpret_cast<void*>(MakeString));
        HookJump(0xd13ae0,reinterpret_cast<void*>(MakeDialog));
        HookJump(0xd13bb0,reinterpret_cast<void*>(ShowDialog));
        HookJump(0xce2520,reinterpret_cast<void*>(ReleaseWindow));
        HookJump(0xf03fc8,reinterpret_cast<void*>(Precision));
        for (U init:{0x1088c40,0x1088c50,0x1088c60,0x1088ca0,0x1088ce0,0x1088d20}) Call(init);
    }
    ~Original() {
        for (U cleanup:{0x10bae30,0x10bae00,0x10badd0,0x10bada0,0x10bad70,0x10bad40}) Call(cleanup);
        for (auto name:names) Check(!console32::FindCommand(name));
        Check(!String(0x1529f60).size && !String(0x1529f7c).size);
        console32::FinishCommands();
    }
    void Describe(const char* name) {
        auto* cmd=console32::FindCommand(name);
        Check(cmd!=nullptr);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    void Begin() {
        Word(0x18c98ac)=0;
        Call(0x405770,{0,0x1529f7c},{P(Start()),U(std::strlen(Start()))});
        Call(0x405770,{0,0x1529f60},{P("seed"),4});
    }
    void Execute(const char* line) { console32::ExecuteCommand(line); }
    void Show() {
        Status(Word(0x18ca568),Word(0x15268e4),Word(0x18c98ac),
               String(0x1529f60).c_str(),String(0x1529f7c).c_str());
    }
};
} // namespace framedump
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return framedump::Run<framedump::Original>(argc,argv);
}
