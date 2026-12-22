#include "script_state.h"
#include "bvser.h"
#include "../movieduration_fixture.h"

namespace duration {
using bvser32::Word;
static U disk[24],vfsTable[4],vfs;
static U reader[12],timer[6],sound[12];
static U *file=reader,*clock=timer,*output=sound;
static U __cdecl Empty() { return 0; }
static U* __thiscall ResolvePath(U self,U* out,const char* path,U info) {
    Check(self==P(&vfs) && !info);
    auto* name=Resolve(path);
    std::memset(out,0,28);
    std::strcpy(reinterpret_cast<char*>(out+1),name);
    out[5]=U(std::strlen(name));
    out[6]=15;
    return out;
}
extern "C" __attribute__((used)) U __stdcall MoviePath(U* audio,U* timer,U runtime,U* raw,U* reader) {
    Check(runtime==0x204);
    Open(reinterpret_cast<const char*>(raw+1));
    *audio=P(&output); *timer=P(&clock); *reader=P(&file);
    return 0x138;
}
static __attribute__((naked)) void FromFile() {
    asm volatile("popl %edx; pushl %ecx; pushl %eax; pushl %edx; jmp _MoviePath@20");
}
static void __thiscall Cleanup(U self) { Check(self==P(&file) || self==P(&clock) || self==P(&output)); }
static U __thiscall Info(U p,U* out,U err) {
    Check(p==0x138 && err==0x1689270); Header();
    out[0]=Tracks();out[11]=Rate();out[12]=Frames();return 1;
}
static void __thiscall StopCodec(U,U) { Stop(); }
static U __thiscall CodecStatus(U,U) { return Status(); }
static void __thiscall PumpCodec(U,U) { Pump(); }
static int __thiscall DecodeCodec(U,U) { Decode(); return 0; }
static void __thiscall ReleaseCodec(U,U) { Release(); }
struct Original {
    script32::State vm;
    Original() {
        Call(0x1066540);
        Call(0x108ccc0);
        auto form=Word(0x1528288);
        Check(form==0x18f0328);
        Check(!std::strcmp(reinterpret_cast<char*>(Word(form+4)),"GetMovieDuration"));
        Check(!std::strcmp(reinterpret_cast<char*>(Word(form+12)),"GetMovieDuration(localFileName)"));
        Call(bvser32::Slot(form,0),{0,form},{P(vm.wrapper)});
    }
    void Enable(bool enabled) { Word(0x18f0324)=enabled?0x204:0; }
    float Run(const char* script) {
        Check(!vm.Run(script));
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        U top=Word(vm.Get()+32);
        Check(Word(top-8)==3);
        U bits=Word(top-4);
        Call(0x426690,{},{vm.Get(),1});
        float value;
        std::memcpy(&value,&bits,4);
        return value;
    }
};
static void Setup() {
    bvser32::Redirect();
    reader[10]=timer[5]=sound[11]=U(Cleanup);
    vfsTable[3]=U(ResolvePath);
    vfs=P(vfsTable);
    disk[22]=P(&vfs);
    Word(0x18ca488)=P(disk);
    HookJump(0x47b920,reinterpret_cast<void*>(Empty));
    HookJump(0xa71ab0,reinterpret_cast<void*>(FromFile));
    HookJump(0xf502a0,reinterpret_cast<void*>(Info));
    HookJump(0xf4fed0,reinterpret_cast<void*>(StopCodec));
    HookJump(0xf4f4b0,reinterpret_cast<void*>(CodecStatus));
    HookJump(0xf52a20,reinterpret_cast<void*>(PumpCodec));
    HookJump(0xf4fe20,reinterpret_cast<void*>(DecodeCodec));
    HookJump(0xf4f450,reinterpret_cast<void*>(ReleaseCodec));
}
} // namespace duration
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    duration::Setup();
    return duration::Run<duration::Original>(argc,argv);
}
