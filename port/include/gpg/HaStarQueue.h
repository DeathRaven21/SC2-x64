#pragma once
#include <utility>
#include <vector>

namespace gpg::HaStar {

// 0xb71f20. A min-heap with stable integer handles. A removed handle's
// index becomes a link to the next available handle until it is reused.
template<class T> class OpenQueue {
public:
    struct Entry { float priority; T node; int handle; };

    bool Empty() const { return mHeap.empty(); }
    const Entry& Top() const { return mHeap.front(); }
    void Clear() { // 0xb71f70
        mHeap.clear();
        mIndex.clear();
        mFree = -1;
    }
    int Push(float priority, T node) { // 0xb73c90
        int index = static_cast<int>(mHeap.size());
        int handle = mFree;
        if (handle < 0) {
            handle = static_cast<int>(mIndex.size());
            mIndex.push_back(index);
        } else {
            mFree = mIndex[handle];
            mIndex[handle] = index;
        }
        mHeap.push_back({priority, node, handle});
        SiftUp(index);
        return handle;
    }
    void ChangeKey(int handle, float priority) { // 0xb73d20
        int index = mIndex[handle];
        float old = mHeap[index].priority;
        mHeap[index].priority = priority;
        if (old > priority) SiftUp(index);
        else SiftDown(index, static_cast<int>(mHeap.size()));
    }
    void Pop() { // 0xb74190
        int last = static_cast<int>(mHeap.size()) - 1;
        if (last) {
            Swap(0, last);
            SiftDown(0, last);
        }
        const int handle = mHeap.back().handle;
        mIndex[handle] = mFree;
        mFree = handle;
        mHeap.pop_back();
    }

private:
    void Swap(int a, int b) { // 0xb74720
        std::swap(mHeap[a], mHeap[b]);
        mIndex[mHeap[a].handle] = a;
        mIndex[mHeap[b].handle] = b;
    }
    // 0xb73fd0: equal priorities move up. 0xb74070: equal priorities stay
    // in place when moving down, and the left child wins a tie.
    void SiftUp(int i) {
        while (i > 0) {
            const int parent = (i - 1) / 2;
            if (mHeap[i].priority > mHeap[parent].priority) break;
            Swap(i, parent);
            i = parent;
        }
    }
    void SiftDown(int i, int count) {
        while (i < count / 2) {
            const int left = i * 2 + 1, right = left + 1;
            int best = mHeap[i].priority > mHeap[left].priority ? left : i;
            if (right < count && mHeap[best].priority > mHeap[right].priority) best = right;
            if (best == i) break;
            Swap(i, best);
            i = best;
        }
    }

    std::vector<Entry> mHeap;
    std::vector<int> mIndex;
    int mFree = -1;
};
} // namespace gpg::HaStar
