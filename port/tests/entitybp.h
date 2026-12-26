#pragma once
#include "blueprint_vm.h"
#include <cstring>

#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
#include "../src/moho/EntityBlueprint.h"
#include "../src/moho/BatchFactory.h"
#include "gpg/Log.h"
#else
#include "orig32/batchtex.h"
#include <cstdarg>
#include <windows.h>
#endif

namespace entitytest {
using namespace bptest;
inline std::string trace;
inline bool LoadIcon(const char* name) {
    trace+="load(";
    trace+=name;
    trace+=")";
    return !std::strstr(name,"/missing") && !std::strstr(name,"partial_over");
}
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
using namespace Moho;
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path,ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher && type==gpg::RTYPE_Of<SBatchTextureData>());
        if (!LoadIcon(path)) return {};
        std::uint8_t bytes[256]{};
        auto data=std::make_shared<SBatchTextureData>();
        Check(data->Assign(16,16,bytes,64));
        return data;
    }
};
inline Host host;
inline BatchTextureCache cache;
inline gpg::RType* type;
struct Logger final : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) trace+="log("+text+")";
    }
};
inline Logger logger;
inline void Register() {
    BATCHTEXTURE_RegisterReflection();
    ENTITY_RegisterBlueprintReflection();
    ENTITY_RegisterBlueprintReflection();
    type=gpg::RTYPE_Of<REntityBlueprint>();
    gpg::GetLogBuffer()->AddTarget(&logger);
}
inline void Shutdown() {
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    Check(!RBlueprint::InstanceCount());
}
#else
using namespace batch32;
inline U type;
inline Shared<Data>* __cdecl GetData(Shared<Data>* out,const char* name) {
    *out={};
    if (LoadIcon(name)) {
        Shared<Raw> raw{};
        unsigned char pixels[256]{};
        Call(0x44dc10,{0,16},{P(&raw),16,P(pixels)});
        *out=raw.ptr->data;
        ++out->control->strong;
        Call(0x44e880,{P(&raw)});
    }
    return out;
}
inline void __cdecl Warning(const char* format,...) {
    va_list ap;
    va_start(ap,format);
    char temp[1024]{};
    std::vsnprintf(temp,sizeof temp,format,ap);
    va_end(ap);
    trace+="log("+std::string(temp)+")";
}
inline void Register() {
    blueprint32::Register();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0x4538c0,reinterpret_cast<void*>(GetData));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Warning));
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (U f:{0x1063ec0,0x1063f00,0x10655e0,0x1065600,0x10675d0,
              0x1067b10,0x1067ff0,0x1068010,0x1068a30,0x1068a10}) Call(f);
    type=Lookup(0x153659c);
}
inline void Shutdown() {
    Check(!Word(Call(0x5488b0)+0x24));
    ReleaseType(type);
    for (U f:{0x109e9c0,0x109ea50,0x109ea20,0x1099ce0,0x1099ca0,0x1099c60}) Call(f);
}
#endif
} // namespace entitytest
