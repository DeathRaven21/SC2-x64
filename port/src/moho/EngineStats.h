// Statistics hierarchy. The engine stores each StatItem in an intrusive
// sibling ring. The parent's ring head terminates iteration with mItem=null.
#pragma once
#include "gpg/DListNode.h"
#include "gpg/TimedMutex.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace Moho {

template<class T> class TDatTreeItem {
    struct Link : gpg::DListNode {
        T* mParent;
        T* mItem;
        Link(T* parent, T* item) : mParent(parent), mItem(item) {}
        T* Next() const { return static_cast<Link*>(mNext)->mItem; }
    };
    Link mSiblings;
    Link mChildren;
protected:
    explicit TDatTreeItem(T* self) : mSiblings(nullptr, self), mChildren(self, nullptr) {}
    ~TDatTreeItem() {                                    // 0x40f7b0
        SetParent(nullptr);
        mChildren.Unlink();
    }
public:
    TDatTreeItem(const TDatTreeItem&) = delete;
    TDatTreeItem& operator=(const TDatTreeItem&) = delete;
    T* Parent() const { return mSiblings.mParent; }
    T* FirstChild() const { return mChildren.Next(); }
    T* NextSibling() const { return mSiblings.Next(); }
    void SetParent(T* parent) {                          // 0x40ff80
        mSiblings.Unlink();
        mSiblings.mParent = parent;
        if (parent) mSiblings.MoveToTailOf(&parent->mChildren);
    }
};

struct StatSample { int frame; float value; };          // 0x41be70

class StatItem : public TDatTreeItem<StatItem> {
public:
    explicit StatItem(const char* name);               // 0x40fdb0
    virtual ~StatItem();                               // 0x40b820, 0x41c630
    void SetType(int type);                            // 0x4101c0, 0x4101f0
    void Add(int delta) { mValue.fetch_add(delta); }    // 0x4103f0

    // Integer and float values share the same atomic 32-bit field.
    std::atomic<int> mValue{0};                         // +0x24
    std::string mString;                               // +0x28
    std::atomic<int> mPrevValue{0};                     // +0x44
    std::string mPrevString;                           // +0x48
    std::vector<StatSample> mHistory;                   // +0x64
    std::string mName;                                 // +0x74
    std::atomic<int> mType{0};                          // +0x90
    std::atomic<int> mMode{0};                          // +0x94
    mutable std::recursive_mutex mMutex;               // +0x98
};

template<class T> class Stats {
public:
    Stats();                                            // 0x40b650
    ~Stats();                                           // 0x40b880
    Stats(const Stats&) = delete;
    Stats& operator=(const Stats&) = delete;
    virtual void Remove(const char* path);              // 0x40b6e0
    // Nodes belong to the tree and survive until removal of the node or
    // an ancestor. To allow concurrent removals, hold mMutex across both
    // FindUnlocked and use of the returned pointer.
    T* GetItem(const char* path, bool create = true);    // 0x410220
    T* Root() const { return mRoot; }

    T* mRoot;                                          // +0x04
    gpg::TimedMutex mMutex;                            // +0x08
    std::uint64_t mRemovalGeneration = 0;              // native cache invalidation, under mMutex
    // Caller holds mMutex. The raw lookup leaves the new leaf's type unset.
    T* FindUnlocked(const char* path, bool create, bool* created = nullptr);
};

class EngineStats final : public Stats<StatItem> {
public:
    EngineStats();                                     // 0x40b790
    static EngineStats& Get();                          // 0x40b990

    std::string mLogName;                              // +0x10
    std::string mLogPath;                              // +0x2c
    int mFrame = 0;                                    // +0x48
    bool mLogging = false;                             // +0x4c
};

} // namespace Moho
