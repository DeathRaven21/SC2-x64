// Moho::IdPool: see IdPool.h. Transcribed from the disassembly (three of these functions are not in the decomp).
#include "IdPool.h"

namespace Moho {

// 0x4037b0 (stack = this): empty pool with one empty period set in the ring.
IdPool::IdPool() : mNextId(0) {
    BVIntSet empty;
    mRecent.push_back(empty);
}

// 0x403850 (ecx = this): the smallest reusable id if there is one, else a new id.
unsigned IdPool::Allocate() {
    if (mReleased.mWords.mStart != mReleased.mWords.mEnd) {
        unsigned id = mReleased.GetNext(0xffffffffu);
        mReleased.Remove(id);
        return id;
    }
    unsigned id = mNextId;
    mNextId = id + 1;
    return id;
}

// 0x403880 (ecx = this, stack = id): the id joins the set of the current period.
void IdPool::Release(unsigned id) {
    mRecent.back().Add(id);
}

// 0x4038c0 (stack = this): start a new period. When the ring is full, the ids of the oldest period become
// reusable; if that frees the ids just below mNextId, mNextId moves down and those ids leave the set.
void IdPool::Update() {
    if (mRecent.full()) {
        BVIntSet& oldest = mRecent.front();
        if (oldest.mWords.mStart != oldest.mWords.mEnd) {
            unsigned e = oldest.Max();
            unsigned b = oldest.GetNext(0xffffffffu);
            mReleased.AddRange(oldest, b, e);
            unsigned next = mNextId;
            if (next != 0) {
                unsigned top = next - 1;
                do {
                    unsigned w = (top >> 5) - mReleased.mFirstWord;
                    if (w >= static_cast<unsigned>(mReleased.mWords.size())) break;
                    if (((mReleased.mWords[w] >> (top & 0x1f)) & 1u) == 0) break;
                    --next; --top;
                } while (next != 0);
            }
            if (next != mNextId) {
                BVIntSet::Iterator last{&mReleased, mReleased.Max()};
                BVIntSet::Iterator first = mReleased.LowerBound(next);
                mReleased.EraseRange(first, last);
                mNextId = next;
            }
        }
        mRecent.pop_front();
    }
    BVIntSet empty;
    mRecent.push_back(empty);
}

} // namespace Moho
