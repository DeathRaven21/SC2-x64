#include "script_state.h"
#include "disk.h"
#include <shellapi.h>
#include "../appboot_fixture.h"

namespace appboot {
using disk32::Word;
using disk32::U;
static U resources[0x120/4];
static wchar_t** split;
static const wchar_t* WINAPI CommandText() { return Command(); }
static wchar_t** WINAPI Split(const wchar_t* command,int* count) {
    if (split) LocalFree(split);
    return split=CommandLineToArgvW(command,count);
}
static U __thiscall OpenFile(const char* path,U flags) {
    Check(flags==0x12 && Word(0x18ca464)==GetCurrentThreadId() && Word(0x18f31f8));
    return Open(path);
}
extern "C" __attribute__((used)) U __cdecl BootRead(U out,const char* path) {
    Check((resources[0x5c/4]&255) && Word(0x18ca464)==GetCurrentThreadId() && Word(0x18f31f8));
    Check(Call(0xb5c9c0,{},{P("unsigned int")})!=0);
    const char* code=Read(path);
    return Call(0xb5abb0,{0,U(std::strlen(code))},{out,P(code)});
}
static __attribute__((naked)) void FileView() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _BootRead\n\taddl $8,%esp\n\tret");
}
static void Setup() {
    disk32::Setup();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    SetImport(0x10c553c,reinterpret_cast<void*>(CommandText));
    SetImport(0x10c5620,reinterpret_cast<void*>(Split));
    SetImport(0x10c5384,reinterpret_cast<void*>(GetFullPathNameA));
    HookJump(0x475430,reinterpret_cast<void*>(FileView));
    HookJump(0x4f9100,reinterpret_cast<void*>(OpenFile));
    Call(0xb7ca30);
    Call(0xb5dff0);
    Word(0x18ca4b4)=P(resources);
}
static void Exercise(int argc,const char* const* argv) {
    Word(0x16875a0)=U(argc);
    Word(0x16875a4)=P(argv);
    Word(0x18ca464)=0;
    bool ok=(Call(0x522ca0)&255)!=0;
    bool attached=(Word(0x1937608)&1)!=0;
    if (attached) Check(Word(0x19375fc) && Word(0x1937600) && (Word(0x1937604)&255));
    Check(bool(Word(disk32::disk+0x58))==ok);
    std::printf(" %d%d",int(ok),int(attached));
    if (attached) {
        Call(0x109c960);
        Word(0x1937608)=0;
    }
    Call(0x470e80,{disk32::disk,0,0});
    Call(0x4d6840,{0,0,0,0,P(resources)});
}
static void Finish() {
    if (split) LocalFree(split);
    if (Word(0x18f31f8)) {
        auto history=Word(0x18f31f8);
        Word(0x18f31f8)=0;
        Call(Word(Word(history)),{0,history},{1});
    }
    disk32::Finish();
}
} // namespace appboot

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    appboot::Setup();
    int result=appboot::Run(argc>1?unsigned(std::atoi(argv[1])):512);
    appboot::Finish();
    return result;
}
