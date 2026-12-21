#include "gpg/Dxt5.h"
#include <cstring>

namespace gpg::gal {

bool Dxt5Layout::Set(uint32_t w,uint32_t h) {
    const uint64_t x = (uint64_t(w)+3)/4;
    const uint64_t y = (uint64_t(h)+3)/4;
    if (!x || !y || x*y > UINT32_MAX/16) return false;
    pitch = uint32_t(x*16);
    rows = uint32_t(y);
    bytes = pitch*rows;
    return true;
}
bool CopyDxt5Rows(const void* source,size_t stride,const Dxt5Layout& layout,MemBuffer<char>& out) {
    if (!source || stride<layout.pitch || !layout.pitch || !layout.rows ||
        uint64_t(layout.pitch)*layout.rows!=layout.bytes || stride>SIZE_MAX/layout.rows) return false;
    const auto* data = static_cast<const char*>(source);
    if (stride==layout.pitch) {
        if (out.Size()!=layout.bytes) out = CopyMemBuffer(data,layout.bytes);
        else std::memmove(out.mBegin,data,layout.bytes);
    } else {
        if (out.Size()!=layout.bytes) out = AllocMemBuffer(layout.bytes);
        for (size_t row=0; row<layout.rows; ++row)
            std::memcpy(out.mBegin+row*layout.pitch,data+row*stride,layout.pitch);
    }
    return true;
}

static uint32_t Little32(const unsigned char* p) {
    return p[0] | (uint32_t(p[1])<<8) | (uint32_t(p[2])<<16) | (uint32_t(p[3])<<24);
}

bool ReadDxt5DDS(const void* data,size_t size,MemBuffer<char>& out,uint32_t& width,uint32_t& height) {
    // 0xb9ce10 only checks the two signatures. Check bounds as well before
    // reading the DDS header and the compressed image at offset 128.
    const auto* p = static_cast<const unsigned char*>(data);
    if (!p || size<128 || std::memcmp(p,"DDS ",4) || std::memcmp(p+84,"DXT5",4)) return false;
    const uint32_t w = Little32(p+16), h = Little32(p+12);
    Dxt5Layout layout;
    if (!layout.Set(w,h) || layout.bytes>size-128) return false;
    if (!CopyDxt5Rows(p+128,layout.pitch,layout,out)) return false;
    width = w;
    height = h;
    return true;
}

} // namespace gpg::gal
