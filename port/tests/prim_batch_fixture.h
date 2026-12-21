#pragma once
#include "float_fixture.h"
#include <vector>

namespace geometry {
using U=std::uint32_t;
using Index=std::uint16_t;

static U Digest(const void* data,std::size_t bytes) {
    auto* p=static_cast<const unsigned char*>(data);
    U hash=2166136261u;
    for (std::size_t i=0;i<bytes;++i) hash=(hash^p[i])*16777619u;
    return hash;
}
template<class V> void Trace(unsigned topology,const V* vertices,unsigned n,const Index* indices,
                             unsigned m,const void* view,const void* projection,bool changed) {
    static_assert(sizeof(V)==24);
    std::printf("batch %u %u %u %08x %08x %08x %08x %u\n",topology,n,m,
                Digest(vertices,n*24),Digest(indices,m*2),Digest(view,64),Digest(projection,64),unsigned(changed));
    if (n<64) for (unsigned i=0;i<n;++i) floats::Print(vertices[i]);
    if (m<96) for (unsigned i=0;i<m;++i) std::printf("%04x",unsigned(indices[i]));
    std::putchar('\n');
}
} // namespace geometry
