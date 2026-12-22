#include "fresh_script.h"
#include "statvalues.h"
#include "../armydump_fixture.h"

namespace armydump {
static void __cdecl Capture(const char* fmt,...) {
    va_list args;
    va_start(args,fmt);
    char text[1024]{};
    _vsnprintf(text,sizeof(text)-1,fmt,args);
    va_end(args);
    std::printf("<%s>",text);
}
// Supply just the two reference-counted wx fields read by the executable.
// Never call a real dialog or its base window destructor.
static void __thiscall ReleaseWindow(void*) {}
static void SeedDirectory(const std::string& path) {
    struct Storage {
        U refs=2,length=0,capacity=255;
        wchar_t value[256]{};
    } value;
    Verify(!path.empty() && path.size()<255);
    value.length=U(path.size());
    std::copy(path.begin(),path.end(),value.value);
    U dialog[0x180/4]{},result=0;
    dialog[0x170/4]=dialog[0x178/4]=P(value.value);
    Call(0x821850,{P(&result),P(dialog)});
    Verify(result==P(value.value) && value.refs==3);
    stats32::Text utf8{};
    Call(0xb803c0,{0,result},{P(&utf8)});
    Verify(path==stats32::Take(utf8));
    Call(0x405770,{0,0x15291f4},{P(path.c_str()),U(path.size())});
    HookJump(0xce2520,reinterpret_cast<void*>(ReleaseWindow));
    Call(0x823770,{0,P(dialog)});
    Verify(value.refs==1);
}
static void Play(U sim,const Trial& t) {
    Folder folder;
    SetImport(0x10c5368,reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558,reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5514,reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    U armies=Word(sim+0x938),rules=Word(sim+0x8cc);
    for (U j=0;j<t.count;++j) {
        U stats=Word(Word(armies+4*j)+0x2b4);
        t.Fill(j,[&](const char* name,float v){
            Call(0x64e0f0,{0,stats,0,0,0,P(&v)},{P(name)});
        },[&](const char* name,U i,float v){
            U bp=Call(0x5b6f60,{0,rules},{i});
            Call(0x8223b0,{0,stats},{P(name),bp,Bits(v)});
        });
    }
    Call(0x107e020);
    SeedDirectory(folder.path);
    // A populated cache bypasses the original GUI and user profile entirely.
    Verify(Word(0x1529208)==folder.path.size() &&
           folder.path==reinterpret_cast<stats32::Text*>(0x15291f4)->c_str());
    Call(0x1080440);
    Word(sim+0x954)=0xff;
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Capture));
    Commands(t,folder,[&](const char* line,bool cheats){
        *reinterpret_cast<unsigned char*>(sim+0x906)=cheats;
        Call(0x861fa0,{},{sim,P(line),0,Word(armies),0});
    });
    HookJump(0xb7d2b0,reinterpret_cast<void*>(clients::WriteLog));
    for (U p=Word(sim+0xaac);p!=Word(sim+0xab0);p+=28)
        std::printf("[%s]",reinterpret_cast<stats32::Text*>(p)->c_str());
    Call(0x10b2390);
    Call(0x10b00f0);
}
} // namespace armydump
int main(int argc,char** argv) {
    return freshscript::Cases<armydump::Trial>(argc,argv,{},armydump::Play);
}
