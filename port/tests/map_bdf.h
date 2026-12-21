#pragma once
#include "stored_bdf.h"
#include <cstdlib>
#include <cstring>

namespace mapbdf {
inline bool mounted;
inline Bytes payload;
struct Reader : BaseIO {
    static inline std::size_t offset;
    void* Alloc(std::size_t n) override { return std::malloc(n); }
    void Free(void* p) override { std::free(p); }
    void* AllocSection(unsigned,unsigned n) override { return Alloc(n); }
    void FreeSection(unsigned,void* p) override { Free(p); }
    void* Open(const char* key) override {
        if (std::strcmp(key,"entry.win.bdf")) std::abort();
        offset=0;return this;
    }
    void Close(void*) override {}
    bool Read(void*,void* p,unsigned n) override {
        if (n>payload.size()-offset) return false;
        std::memcpy(p,payload.data()+offset,n);
        offset+=n;
        return true;
    }
};
} // namespace mapbdf
