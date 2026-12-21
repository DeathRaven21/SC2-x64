#pragma once
#include "gpg/Bdf.h"

namespace Moho {

// The vtables at 0x1340ef0 and 0x1340f10 are identical in this build.
struct BasicBDFLoadInterface : gpg::BdfIO {
    void* Alloc(size_t size) override;
    void Free(void* memory) override;
    void* Open(const char* name) override;
    void Close(void* handle) override;
    bool Read(void* handle, void* data, unsigned count) override;
};
struct PhysicalAllocEntry1BDFLoadInterface : BasicBDFLoadInterface {};
gpg::Bdf::Result DISK_LoadBdf(gpg::Bdf& file, const char* name);                // 0x470ce0
} // namespace Moho
