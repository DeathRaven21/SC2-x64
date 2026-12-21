#pragma once
#include "ByteString.h"
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <vector>

namespace gpg {
class Stream;
class AllocationProfile;

// One registry for all threads participating in a capture. A free can arrive
// on another thread before the allocating scope has been committed.
class AllocationProfiles {
    friend class AllocationProfile;
    mutable std::recursive_mutex mutex_;  // 0x18ca350
    std::vector<AllocationProfile*> threads_; // 0x18ca368
    std::set<uintptr_t> earlyFrees_;     // 0x18f3280
    uint32_t nextId_ = 1;
    static void SizeMismatch();
    void (*onMismatch_)();
public:
    explicit AllocationProfiles(void (*onMismatch)() = SizeMismatch) : onMismatch_(onMismatch) {}
    bool HasEarlyFree(uintptr_t address) const; // 0xbba1b0
    size_t EarlyFreeCount() const;
    void Write(Stream&);                       // 0xbb9300
};

// The registry outlives its profiles. Each profile's stack and pending events
// belong to one recording thread. The registry synchronizes committed data.
class AllocationProfile {
public:
    static constexpr unsigned MaxDepth = 1000, MaxEvents = 200000;
    struct Node {
        uint32_t site = 0;
        ByteString name;
        uint32_t bytes = 0;
        uint32_t id = 0; // stable 32-bit stream identity in place of the x86 address
        Node* parent = nullptr;
        Node* sibling = nullptr;
        Node* child = nullptr;
    };
    struct Frame {
        uint32_t site;
        uintptr_t key;
        Node* node;
        unsigned first;
        uint32_t bytes;
    };
    struct Event { uintptr_t address; uint32_t bytes; };

    explicit AllocationProfile(AllocationProfiles&, const char* name = nullptr); // 0xbb8d70
    ~AllocationProfile();                              // 0xbb8e90
    AllocationProfile(const AllocationProfile&) = delete;
    AllocationProfile& operator=(const AllocationProfile&) = delete;

    static AllocationProfile* Current();               // 0xbb9080
    static void Bind(AllocationProfile*);
    static void Rename(const char* name);              // 0xbb9050
    static void Suspend();                             // 0xbb92d0
    static void Resume();                              // 0xbb92f0
    static void Allocate(uintptr_t address, uint32_t bytes); // 0xbb9090
    static void Free(uintptr_t address, uint32_t bytes);     // 0xbb9120

    void Begin(uint32_t site, uintptr_t key);          // 0xbb93a0
    void End(uintptr_t key);                           // 0xbb93e0
    void SetDetailed(bool enabled) { detailed_ = enabled; }
    const Node& Root() const { return *root_; }
    unsigned Depth() const { return depth_; }
    const Frame& Scope(unsigned i) const { return frames_[i]; }
    unsigned PendingCount() const { return eventCount_; }
    const Event& Pending(unsigned i) const { return events_[i]; }
    size_t LiveCount() const;
private:
    friend class AllocationProfiles;
    static thread_local AllocationProfile* current_;
    static thread_local AllocationProfile* saved_;
    AllocationProfiles& registry_;
    std::array<Frame,MaxDepth> frames_{};
    unsigned depth_ = 0;
    Node* root_;
    std::map<uintptr_t,Node*> live_;
    std::unique_ptr<Event[]> events_;
    unsigned eventCount_ = 0;
    bool detailed_ = false;

    Node* Remove(uintptr_t address);
    void Commit(unsigned frame);                       // 0xbb95e0
    void PrepareSnapshot();                             // 0xbb94a0
};

} // namespace gpg
