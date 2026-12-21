#pragma once
#include "gpg/Bdf.h"
#include <cstdint>
#include <cstring>

namespace Moho {
// Pointers in these map files are relocations into section zero. The slot
// and each record are still fixed-width even on a 64-bit host.
struct MapSection {
    const gpg::Bdf& file;
    const std::uint8_t* base;
    unsigned size;

    unsigned Read(const std::uint8_t* p) const {
        std::uint32_t n;
        std::memcpy(&n,p,4);
        return n;
    }
    const char* String(const std::uint8_t* slot) const {
        auto* text=Array(slot,1,1);
        if (!text || !std::memchr(text,0,size-unsigned(text-base))) return nullptr;
        return reinterpret_cast<const char*>(text);
    }
    const std::uint8_t* Array(const std::uint8_t* slot,unsigned n,unsigned stride) const {
        if (!n) return nullptr;
        auto* data=file.Resolve(0,unsigned(slot-base));
        auto offset=std::uintptr_t(data)-std::uintptr_t(base);
        if (!data || offset>=size || n>(size-offset)/stride) return nullptr;
        return data;
    }
};
} // namespace Moho
