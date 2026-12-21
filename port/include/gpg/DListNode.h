#pragma once

namespace gpg {

// Ring list node, {+0 previous, +4 next}; a node on no list points at itself.
struct DListNode {
    DListNode* mPrev;
    DListNode* mNext;
    DListNode() : mPrev(this), mNext(this) {}
    bool Empty() const { return mNext == this; }
    void Unlink() {                                  // 0x401eb0, also inlined at 0x4069d0
        mPrev->mNext = mNext;
        mNext->mPrev = mPrev;
        mPrev = this;
        mNext = this;
    }
    void MoveToTailOf(DListNode* head) {             // unlink, then insert before the head
        Unlink();
        mPrev = head->mPrev;
        mNext = head;
        head->mPrev = this;
        mPrev->mNext = this;
    }
};

} // namespace gpg
