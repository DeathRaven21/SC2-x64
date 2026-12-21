#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
using Bytes = std::vector<uint8_t>;
inline void Put(Bytes& b, unsigned pos, unsigned x) { memcpy(b.data() + pos,&x,4); }

// DEFLATE stored blocks carry at most 65535 bytes. Use more than one for
// full-size map grids, keeping the same zlib envelope and Adler-32.
inline void AppendStoredBody(Bytes& b,const Bytes& raw) {
    unsigned n = unsigned(raw.size());
    unsigned blocks=n ? (n-1)/65535+1 : 1;
    Put(b,16,n+6+5*blocks);
    Put(b,20,n);
    b.insert(b.end(), {0x78,0x01});
    unsigned a=1,c=0,offset=0;
    do {
        unsigned count=n-offset>65535 ? 65535:n-offset;
        b.insert(b.end(), {uint8_t(offset+count==n),uint8_t(count),uint8_t(count>>8),
                           uint8_t(~count),uint8_t(~count>>8)});
        for (unsigned i=0;i<count;++i) {
            auto v=raw[offset++];
            b.push_back(v);
            a=(a+v)%65521;
            c=(c+a)%65521;
        }
    } while (offset<n);
    b.insert(b.end(), {uint8_t(c>>8),uint8_t(c),uint8_t(a>>8),uint8_t(a)});
}
