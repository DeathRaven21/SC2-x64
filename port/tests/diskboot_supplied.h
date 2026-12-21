#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <cstring>
#include <fcntl.h>
#include <io.h>

// Optional headless check for the two inspected boot scripts. Only those
// exact byte strings can execute. No OS shell APIs, general file readers,
// system folder lookups, game modules, mods or watches are exposed to Lua.
namespace supplied_boot {
using namespace Moho;
using Buffer = gpg::MemBuffer<const char>;
static std::string root;
static unsigned loaded,folders,directories,searches;

static void CheckBoot(bool condition,int line) {
    if (!condition) {
        std::fprintf(stderr,"unexpected game data or bootstrap request at %d\n",line);
        std::abort();
    }
}
#define Require(condition) CheckBoot(bool(condition),__LINE__)
static void CheckPath(const std::string& name,bool directory) {
    DWORD attributes=GetFileAttributesW(gpg::STR_Utf8ToWide(name.c_str()).c_str());
    Require(attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_REPARSE_POINT) &&
            bool(attributes&FILE_ATTRIBUTE_DIRECTORY)==directory);
}
static Buffer Read(const std::string& path,const char* digest) {
    CheckPath(path,false);
    Buffer bytes=DISK_CopyFile(path.c_str());
    Require(bytes.mBegin && bytes.Size()<2048);
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    BYTE data[32];
    DWORD length=sizeof(data);
    Require(CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
            CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) &&
            CryptHashData(hash,reinterpret_cast<const BYTE*>(bytes.mBegin),DWORD(bytes.Size()),0) &&
            CryptGetHashParam(hash,HP_HASHVAL,data,&length,0) && length==sizeof(data));
    CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    std::string actual;
    const char* digits="0123456789abcdef";
    for (auto b:data) {
        actual+=digits[b>>4];
        actual+=digits[b&15];
    }
    Require(actual==digest);
    return bytes;
}
static Buffer Initial(const char* path) {
    Require(!loaded++ && path==root+"\\bin\\GameDataPath.lua");
    return Read(path,"6e7e66f483f3cf41a11d88b8e193146e8f9900f0f67fc7b6142cdcdac501b2ad");
}
static Buffer Include(const char* path) {
    Require(loaded++==1 && path==root+"\\bin\\..\\RetailDataPath.lua");
    return Read(root+"\\RetailDataPath.lua","11707482cdfc58fa10eec31cd6efc29edab921d4090e26afe9459a8f8028676a");
}
static std::wstring Folder(unsigned id) {
    Require(id==5);
    ++folders;
    return L"mock";
}
static std::vector<DiskSearchResult> Directory(const char* path) {
    std::string prefix="mock\\My Games\\Gas Powered Games\\Supreme Commander 2\\";
    Require(path==prefix+"mods\\*" || path==prefix+"maps\\*");
    ++directories;
    return {{".",true},{"..",true}};
}
static std::vector<DiskSearchResult> Find(const char* path) {
    ++searches;
    if (path==root+"\\gamedata\\*.scd") return {{"ui.scd",false},{"fonts.scd",false}};
    Require(path==root);
    return {{"SC2 Game Copy",true}};
}
static int Run() {
    _setmode(_fileno(stdout),_O_BINARY);
    auto base=DISK_LaunchDirectory(L"\"..\\..\\..\\SC2 Game Copy\\unused.exe\"");
    root=disk::Path(base.c_str()).Windows();
    for (auto name:{"","\\bin","\\gamedata"}) CheckPath(root+name,true);
    CheckPath(root+"\\gamedata\\ui.scd",false);
    CheckPath(root+"\\gamedata\\fonts.scd",false);
    DiskBootstrapServices host{};
    host.read=Initial;
    host.include=Include;
    host.folder=Folder;
    host.directory=Directory;
    host.search.find=Find;
    Require(DISK_Initialize("GameDataPath.lua",(root+"\\bin").c_str(),host));
    Require(loaded==2 && folders==2 && directories==2 && searches==2);
    auto* fs=static_cast<CVFSImpl*>(DISK_GetFileSystem());
    Require(fs->Paths().size()==3 && fs->Paths()[0].archive && fs->Paths()[1].archive &&
            !fs->Paths()[2].archive && DISK_Hooks().empty());
    const std::vector<std::wstring> protocols{
        L"http",L"https",L"mailto",L"ventrilo",L"teamspeak",L"daap",L"im"
    };
    Require(DISK_Protocols()==protocols);
    for (auto name:{"/ui/Scenes/wait_anim/wait_anim.win.bdf","/fonts/ARIAL.TTF"}) {
        auto path=fs->Resolve(name);
        Require(!path.empty());
        auto bytes=DISK_ReadFile(path.c_str());
        auto count=uint32_t(bytes.Size());
        Require(count && std::fwrite(&count,sizeof(count),1,stdout)==1 &&
                std::fwrite(bytes.mBegin,1,count,stdout)==count);
    }
    DISK_SetFileSystem({});
    return 0;
}
#undef Require
} // namespace supplied_boot
