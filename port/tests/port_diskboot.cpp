#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Str.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace disk_boot {
using namespace Moho;
static std::unique_ptr<CommandLine> command;
static const wchar_t* CommandText() { return L"\"tmp_diskboot\\fake host.exe\" /test"; }
static std::wstring Folder(unsigned id) {
    std::printf("F%u",id);
    return std::wstring(L"mock\\")+std::to_wstring(id)+(id%2 ? L"\\" : L"");
}
static int Operation(unsigned op,const wchar_t* path,unsigned flags) {
    std::printf("O%u:%u[%s]",op,flags,gpg::STR_WideToUtf8(path).c_str());
    if (path[std::wcslen(path)+1]) std::abort();
    return 117;
}
static void Prepare() { std::printf("%s\n%s\n",DiskFolderBinding.name,DiskFolderBinding.Help()); }
static int Delete(const char* path) { return DISK_RequestDelete(path,Operation); }
static std::string Launch() { return DISK_LaunchDirectory(CommandText()); }
static bool Initialize(const char* script,int argc,const char** argv) {
    auto args=std::make_unique<CommandLine>(argc,argv);
    DiskBootstrapServices host{};
    host.search.commandLine=args.get();
    host.folder=Folder;
    if (!DISK_Initialize(script,"tmp_diskboot",host)) return false;
    command=std::move(args); // retained by the active search path
    return true;
}
static void Reload(const char* root) {
    DiskBootstrapServices host{};
    host.commandText=CommandText;
    host.folder=Folder;
    DISK_Reload(root,host);
}
static std::string Resolve(const char* path) { return DISK_GetFileSystem()->Resolve(path); }
static std::string Read(const char* path) {
    auto bytes=DISK_ReadFile(path);
    return std::string(bytes.mBegin,bytes.Size());
}
static void Describe() {
    auto fs=static_cast<CVFSImpl*>(DISK_GetFileSystem());
    for (auto& entry:fs->Paths())
        std::printf("M[%s|%s|%u]",entry.physical.c_str(),entry.prefix.c_str(),unsigned(bool(entry.archive)));
    static std::size_t begin=0, first=0;
    auto& hooks=DISK_Hooks();
    auto protocols=DISK_Protocols();
    std::printf("H%zu",hooks.size());
    for (;begin<hooks.size();++begin) std::printf("[%s]",hooks[begin].c_str());
    std::printf("P%zu",protocols.size());
    for (;first<protocols.size();++first)
        std::printf("[%s]",gpg::STR_WideToUtf8(protocols[first].c_str()).c_str());
}
static void Execute(const char* path,bool local) {
    ScriptState state;
    auto L=state.Get();
    if (state.Run("prefix='outer:' box={prefix='inner:'}","@setup")) std::abort();
    lua_getglobal(L,"box");
    LuaReference env(L,-1);
    if (!DISK_RunScript(L,path,local ? &env : nullptr) || lua_gettop(L)!=1 ||
        DISK_RunScript(L,"tmp_diskboot/missing.lua") || lua_gettop(L)!=1) std::abort();
    if (local) lua_getfield(L,1,"answer");
    else lua_getglobal(L,"answer");
    std::printf("A[%s]",lua_tostring(L,-1));
    lua_pop(L,2);
}
static void Finish() { DISK_SetFileSystem({}); }
} // namespace disk_boot
#include "diskboot_script.inc"
#include "diskboot_supplied.h"

int main(int argc,char** argv) {
    if (argc==2 && !std::strcmp(argv[1],"--supplied")) return supplied_boot::Run();
    return disk_boot::Run(argc>1 ? std::atoi(argv[1]) : 128);
}
