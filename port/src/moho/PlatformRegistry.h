#pragma once
#include <cstdint>

namespace Moho {

// Root is the original registry's 32-bit predefined key code. An opened
// key is an opaque pointer-sized host token. Names may be null or empty.
struct RegistryHost {
    using Key=uintptr_t;
    virtual ~RegistryHost()=default;
    virtual bool Open(uint32_t root,const char* subkey,uint32_t access,Key& out)=0;
    virtual bool Create(uint32_t root,const char* subkey,uint32_t access,Key& out)=0;
    virtual bool Read(Key,const char* name,void* data,uint32_t& bytes)=0;
    virtual bool Write(Key,const char* name,uint32_t type,const void* data,uint32_t bytes)=0;
    virtual void Close(Key)=0;
    virtual void Log(const char* text)=0;
};

bool PLAT_SetRegistryValue(RegistryHost&,const char* path,const void* data,
                           uint32_t bytes,uint32_t type);                     // 0x4ce4f0
uint32_t PLAT_GetRegistryValue(RegistryHost&,const char* path,void* data,
                               uint32_t capacity);                            // 0x4cf3d0
bool PLAT_SetRegistryDword(RegistryHost&,const char* path,uint32_t value);      // 0x4cf600
bool PLAT_SetRegistryString(RegistryHost&,const char* path,const char* text);  // 0x4cf620

} // namespace Moho
