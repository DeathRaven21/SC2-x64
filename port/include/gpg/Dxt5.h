#pragma once
#include "MemBuffer.h"
#include <cstdint>

namespace gpg::gal {

struct Dxt5Layout {
    uint32_t pitch = 0, rows = 0, bytes = 0;
    bool Set(uint32_t width,uint32_t height);
};

// Extract just the top compressed level. Invalid headers leave outputs alone.
bool ReadDxt5DDS(const void* data,size_t size,MemBuffer<char>& out,uint32_t& width,uint32_t& height);
bool CopyDxt5Rows(const void* source,size_t stride,const Dxt5Layout& layout,MemBuffer<char>& out);

} // namespace gpg::gal
