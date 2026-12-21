#include "disk.h"
#include <vector>

namespace disk_catalog {
using namespace disk32;
struct Info { U flags,size; uint64_t fileTime; };
static void Begin() {
    Setup();
    SetImport(0x10c5464,reinterpret_cast<void*>(QueryPerformanceCounter));
    SetImport(0x10c5468,reinterpret_cast<void*>(QueryPerformanceFrequency));
    HookJump(0xf0008d,reinterpret_cast<void*>(static_cast<int(__cdecl*)(char*,size_t,const char*)>(&strcpy_s)));
    HookJump(0xf000f5,reinterpret_cast<void*>(static_cast<int(__cdecl*)(char*,size_t,const char*)>(&strcat_s)));
    HookJump(0xf00169,reinterpret_cast<void*>(static_cast<int(__cdecl*)(char*,size_t,const char*,size_t)>(&strncat_s)));
}
static bool HasCatalog() { return Call(0x474f90)!=0; }
static bool Load(const char* path,bool setRoot) {
    Call(0x471dd0,{},{disk,P(path),U(setRoot)});
    return HasCatalog();
}
static U LoadBdf(const char* path,bool physical) {
    U bdf[3]{physical ? 0x1527ca4u : 0x1527ca0u,0,0};
    U result=Call(0x470ce0,{0,0,P(path)},{P(bdf)});
    Call(0xb7c260,{0,0,0,0,P(bdf)});
    return result;
}
static U TestRead(const char* path,U length) {
    Stream input(path);
    U out=Call(0x46fcb0,{0,input.object});
    std::vector<char> bytes(length+1);
    for (U n:{0u,1u,length}) {
        U ok=Call(0x46fd90,{0,0x1527ca0},{input.object,P(bytes.data()),n})&255;
        out=(out<<1)|ok;
    }
    return out;
}
static std::string Root() { return reinterpret_cast<Text*>(disk+0x64)->c_str(); }
static std::string Resolve(const char* path) {
    Text result{};
    Call(0x474fc0,{0,0,0,0,P(&result)},{P(path)});
    return stats32::Take(result);
}
static std::string Name(const char* path) {
    Text result{};
    Call(0x474ff0,{0,0,0,0,P(&result)},{P(path)});
    return stats32::Take(result);
}
static bool Stat(const char* path, Info* out) {
    return Call(0x475060,{0,0,0,0,0,P(out)},{P(path)})&255;
}
static auto Read(const char* path) { return Buffer(path); }
static auto Copy(const char* path) { return Buffer(path,true); }
static auto Open(const char* path) { return Stream(path); }
static auto MountFile(const char* path,const char* alias=nullptr) { return Mount(path,alias); }
static void List(const char* path, const char* pattern, bool recurse, std::vector<std::string>& out) {
    stats32::Vector<Text> entries{};
    Call(0x475020,{},{P(path),P(pattern),U(recurse),P(&entries)});
    for (auto* p=entries.begin;p!=entries.end;++p) out.push_back(stats32::Take(*p));
    std::free(entries.begin);
}
} // namespace disk_catalog
#include "../diskcatalog_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    disk_catalog::Begin();
    int status=disk_catalog::Run(argc,argv);
    disk32::Finish();
    return status;
}
