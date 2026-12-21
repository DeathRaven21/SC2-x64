#include "PlatformRegistry.h"
#include "gpg/Str.h"
#include <cstring>
#include <vector>

namespace Moho {
namespace {
struct RegistryPath {
    std::vector<char> text;
    uint32_t root=0x80000001;
    const char* subkey=nullptr;
    const char* name=nullptr;

    explicit RegistryPath(const char* path) : text(path,path+std::strlen(path)+1) {
        // First separator follows the root. Last separator precedes the
        // value name. If there's only one, the value is on the root.
        if (auto first=std::strchr(text.data(),'\\')) {
            *first++=0;
            name=first;
            if (auto last=std::strrchr(first,'\\')) {
                *last=0;
                subkey=first;
                name=last+1;
            }
        }
        static const char* const roots[]={
            "HKEY_CLASSES_ROOT","HKEY_CURRENT_USER","HKEY_LOCAL_MACHINE","HKEY_USERS",
            "HKEY_PERFORMANCE_DATA","HKEY_CURRENT_CONFIG","HKEY_DYN_DATA"
        };
        for (uint32_t i=0;i<7;++i) {
            if (!_stricmp(text.data(),roots[i])) {
                root=0x80000000u+i;
                break;
            }
        }
        // The original uses HKEY_CURRENT_USER for an unknown prefix.
    }
};
} // namespace

bool PLAT_SetRegistryValue(RegistryHost& host,const char* path,const void* data,
                           uint32_t bytes,uint32_t type) {
    if (!path) return false;
    RegistryPath value(path);
    RegistryHost::Key key{};
    if (!host.Create(value.root,value.subkey,0xf003f,key)) {
        host.Log(gpg::STR_Printf("PLAT_SetRegistryValue: Unable to create registry key \"%s\"",
                                  path).c_str());
        return false;
    }
    bool ok;
    try { ok=host.Write(key,value.name,type,data,bytes); }
    catch (...) { host.Close(key); throw; }
    host.Close(key);
    if (!ok) host.Log(gpg::STR_Printf("PLAT_SetRegistryValue: Unable to write registry key \"%s\"",
                                       path).c_str());
    return ok;
}

uint32_t PLAT_GetRegistryValue(RegistryHost& host,const char* path,void* data,uint32_t capacity) {
    if (!path || !data || !capacity) return 0;
    RegistryPath value(path);
    RegistryHost::Key key{};
    if (!host.Open(value.root,value.subkey,0x20019,key)) {
        host.Log(gpg::STR_Printf("PLAT_GetRegistryValue: Unable to open registry key \"%s\"",
                                  path).c_str());
        return 0;
    }
    bool ok;
    try { ok=host.Read(key,value.name,data,capacity); }
    catch (...) { host.Close(key); throw; }
    host.Close(key);
    if (ok) return capacity;
    host.Log(gpg::STR_Printf("PLAT_GetRegistryValue: Unable to read registry key \"%s\"",
                              path).c_str());
    return 0;
}

bool PLAT_SetRegistryDword(RegistryHost& host,const char* path,uint32_t value) {
    return PLAT_SetRegistryValue(host,path,&value,sizeof value,4);
}
bool PLAT_SetRegistryString(RegistryHost& host,const char* path,const char* text) {
    if (!text) text="";
    return PLAT_SetRegistryValue(host,path,text,uint32_t(std::strlen(text)+1),1);
}

} // namespace Moho
