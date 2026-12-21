#pragma once
#include "MemBuffer.h"
#include <cstdint>
#include <string>
#include <vector>

namespace gpg::gal {

class EffectPool;

struct EffectMacro {
    std::string name, definition;

    EffectMacro() = default;                                               // 0xb97cc0
    EffectMacro(const char* key, const char* value)                          // 0xb97d00
        : name(key), definition(value) {}
    EffectMacro(const EffectMacro&) = default;                              // 0xb989f0
    EffectMacro& operator=(const EffectMacro&) = default;
    virtual ~EffectMacro() = default;                                       // 0xb97da0
};

struct EffectContext {
    using Macros = std::vector<EffectMacro>;

    uint32_t source = 0;
    uint8_t flag = 0;
    std::string name, compiledPath;
    MemBuffer<const char> bytes;
    EffectPool* pool = nullptr;                                             // borrowed
    Macros macros;

    EffectContext() = default;                                              // 0xb97df0
    EffectContext(uint8_t, const char*, const char*, const Macros&, EffectPool*);
    EffectContext(uint8_t, const char*, const char*, const MemBuffer<const char>&,
                  const Macros&, EffectPool*);
    EffectContext(const EffectContext&) = default;                           // 0xbb0b50
    EffectContext& operator=(const EffectContext&) = default;                // 0xba4d10
    virtual ~EffectContext() = default;                                     // 0xb98040
    void AddMacro(const char* key, const char* value);
};

} // namespace gpg::gal
