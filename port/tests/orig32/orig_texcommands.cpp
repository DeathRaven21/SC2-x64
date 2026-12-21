#include "console.h"
#include "classic_locale.h"
#include <cstdio>
#include <string>
using U=std::uint32_t;

static U slots[24],ownerSlots[15],*resources=slots,*owner=ownerSlots;
static U __cdecl Device() { return P(&owner); }
static U __thiscall Resources(void*) { return P(&resources); }
static void __thiscall Skip(void*,U v) { std::printf("skip%u ",v); }
static void __thiscall Dump(void*,U stream) {
    U wrapper=stream;
    Call(0x441d60,{P(&wrapper),P("contents"),0,0,0,8});
}
static HANDLE WINAPI Open(LPCWSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES,
                          DWORD mode,DWORD flags,HANDLE) {
    if (access!=GENERIC_WRITE || share || mode!=CREATE_ALWAYS || flags!=FILE_ATTRIBUTE_NORMAL)
        std::abort();
    std::string file;
    while (*name) file+=char(*name++);
    std::printf("file[%s] ",file.c_str());
    return &resources;
}
static BOOL WINAPI Close(HANDLE handle) {
    if (handle!=&resources) std::abort();
    std::printf("closed ");
    return TRUE;
}
static BOOL WINAPI Write(HANDLE handle,LPCVOID data,DWORD n,LPDWORD count,LPOVERLAPPED) {
    if (handle!=&resources) std::abort();
    std::printf("write[%.*s] ",int(n),static_cast<const char*>(data));
    *count=n;
    return TRUE;
}
static void Describe(const char* name) {
    auto* c=console32::FindCommand(name);
    std::printf("%s [%s]\n",c->name,c->help);
}
static void Run(const char* line) {
    console32::ExecuteCommand(line);
    std::putchar('\n');
}

#include "../texcommands_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    ownerSlots[14]=P(reinterpret_cast<void*>(Resources));
    slots[0]=P(reinterpret_cast<void*>(Skip));
    slots[23]=P(reinterpret_cast<void*>(Dump));
    SetImport(0x10c5558,reinterpret_cast<void*>(Open));
    SetImport(0x10c5514,reinterpret_cast<void*>(Write));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    Call(0x1063cd0);
    Call(0x1063d10);
    const int result=Exercise(argc>1?std::atoi(argv[1]):1000);
    console32::Destroy(*reinterpret_cast<console32::Command*>(0x1527a14));
    console32::Destroy(*reinterpret_cast<console32::Command*>(0x1527a04));
    if (console32::FindCommand("ren_MipSkipLevels") || console32::FindCommand("DumpPreloadedTextures")) return 4;
    console32::FinishCommands();
    return result;
}
