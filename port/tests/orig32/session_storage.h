#pragma once
#include "vector_unwind.h"

// Verify the original code paths while exercising the corresponding owners
// on valid inputs. Do not synthesize a failing allocation or cross CRTs with
// an exception.
namespace storage32 {
using namespace vector32;

inline void Calls(U instruction,U target) {
    Expect((Read(instruction)&255)==0xe8 && instruction+5+Read(instruction+1)==target);
}
inline void Release(U constructor,U handler,U cleanup,U target) {
    Cleanup(constructor,{handler});
    Calls(cleanup,target);
}
inline void Blocks(U helper,U stride,U count,std::initializer_list<U> sites) {
    for (auto site:sites) {
        Calls(site,helper);
        // Fixed callers load ECX immediately before the call or just before
        // saving ESP into their frame. The deque map count is computed.
        if (count) {
            U load=(Read(site-3)&0xffffff)==0xf06589?site-8:site-5;
            Expect((Read(load)&255)==0xb9 && Read(load+1)==count);
        }
    }
    // MSVC checks UINT_MAX / count >= sizeof(value) before constructing
    // the node. Its short and full-width CMP encodings use the same branch.
    Expect(Read(helper)==0x33ffc883 && Read(helper+4)==0x83f1f7d2);
    U cmp=helper+10;
    if (stride<=127) {
        Expect((Read(cmp)&0xffffff)==(0xf883|(stride<<16)));
        cmp+=3;
    } else {
        Expect((Read(cmp)&255)==0x3d && Read(cmp+1)==stride);
        cmp+=5;
    }
    Expect((Read(cmp)&0xffff)==0x2c73);
    Calls(cmp+41,0xf0dc2a);
}
} // namespace storage32
