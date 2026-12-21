// Moho::IdPool: literal 64-bit port of exe 0x4037b0 .. 0x4038c0 (+ destructor forms 0x403ee0 / 0x403f30).
// Hands out integer ids. A released id is not reused at once: it sits in the set of the current Update() period and
// becomes available again when that set leaves a ring of 99 periods (N = 100 slots, one always free).
// 32-bit layout: [+0x000] next id, [+0x008] BVIntSet of reusable ids, [+0x028] ring of 100 BVIntSet (0x20 each),
// [+0xca8] ring head, [+0xcac] ring tail; size 0xcb0.
// The method names are descriptive: the exe has no symbols for them.
#pragma once
#include "BVIntSet.h"
#include "FixedRing.h"

namespace Moho {

class IdPool {
public:
    unsigned mNextId;                          // smallest id never handed out (lowered again when the top ids come back)
    BVIntSet mReleased;                        // ids free for reuse
    FixedRing<BVIntSet, 100> mRecent;          // ids released in each of the latest periods, newest at the back

    IdPool();                                  // 0x4037b0
    ~IdPool() = default;                       // 0x403f30 (deleting form 0x403ee0): ring cleared, then mReleased

    unsigned Allocate();                       // 0x403850
    void Release(unsigned id);                 // 0x403880
    void Update();                             // 0x4038c0
};

} // namespace Moho
