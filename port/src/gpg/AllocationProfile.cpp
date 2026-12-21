#include "gpg/AllocationProfile.h"
#include "gpg/Stream.h"
#include <algorithm>
#include <cassert>
#include <csignal>
#include <cstring>
#include <stdexcept>
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace gpg {
namespace {
using Node = AllocationProfile::Node;
using Lock = std::lock_guard<std::recursive_mutex>;

// Internal suppression nests independently of the explicit TLS save slot.
class SuppressRecording {
    AllocationProfile* previous_ = AllocationProfile::Current();
public:
    SuppressRecording() { AllocationProfile::Bind(nullptr); }
    ~SuppressRecording() { AllocationProfile::Bind(previous_); }
};

// 0xbba230, 0xbbb0c0. Grow by half, with a minimum increment of one.
void Push(std::vector<Node*>& stack, Node* item) {
    if (stack.size() == stack.capacity()) {
        const size_t n = stack.size();
        stack.reserve(n + (n > 1 ? n/2 : 1));
    }
    stack.push_back(item);
}

void WriteBlock(Stream& s, const void* data, unsigned length) {
    if (s.mWritePos && size_t(s.mWriteEnd - s.mWritePos) >= length) {
        std::memcpy(s.mWritePos, data, length);
        s.mWritePos += length;
    } else {
        s.VirtWrite(static_cast<const char*>(data), length);
    }
}

// 0xbb9810. Each field has its own buffered write and overflow check.
void WriteNodes(Stream& out, const Node* node) {
    for (; node; node = node->sibling) {
        if (!node->bytes) continue;
        const uint32_t parent = node->parent ? node->parent->id : 0;
        WriteBlock(out, "BOAE", 5);
        WriteBlock(out, &node->id, 4);
        WriteBlock(out, &node->site, 4);
        WriteBlock(out, &node->bytes, 4);
        WriteBlock(out, &parent, 4);
        WriteNodes(out, node->child);
    }
}
} // namespace

// 0xbb8ce0, 0xbb8d00 and TLS callback 0xbb8d60 return immediately.
// The compiler hook wrappers save and restore registers without changing a
// binding. Native TLS needs no corresponding entry or exit handler.
thread_local AllocationProfile* AllocationProfile::current_ = nullptr; // TLS +0x08
thread_local AllocationProfile* AllocationProfile::saved_ = nullptr;   // TLS +0x1c

void AllocationProfiles::SizeMismatch() { // DebugBreak at 0xbb9170
#if defined(_MSC_VER)
    __debugbreak();
#elif defined(__clang__)
    __builtin_debugtrap();
#else
    std::raise(SIGTRAP);
#endif
}

bool AllocationProfiles::HasEarlyFree(uintptr_t address) const {
    Lock lock(mutex_);
    return earlyFrees_.find(address) != earlyFrees_.end();
}
size_t AllocationProfiles::EarlyFreeCount() const {
    Lock lock(mutex_);
    return earlyFrees_.size();
}
size_t AllocationProfile::LiveCount() const {
    Lock lock(registry_.mutex_);
    return live_.size();
}

AllocationProfile::AllocationProfile(AllocationProfiles& profiles, const char* name)
    : registry_(profiles), events_(new Event[MaxEvents]) {
    auto root = std::make_unique<Node>();
    root->name.Assign(name);
    Lock lock(registry_.mutex_);
    registry_.threads_.push_back(this);
    root_ = root.release();
}

AllocationProfile::~AllocationProfile() {
    if (current_ == this) current_ = nullptr;
    if (saved_ == this) saved_ = nullptr;
    SuppressRecording pause;
    {
        Lock lock(registry_.mutex_);
        auto& threads = registry_.threads_;
        threads.erase(std::find(threads.begin(), threads.end(), this));
    }
    // Hold child lists separately and release siblings from first to last.
    std::vector<Node*> stack;
    Push(stack, root_);
    while (!stack.empty()) {
        Node* node = stack.back();
        stack.pop_back();
        while (node) {
            if (node->child) Push(stack, node->child);
            Node* next = node->sibling;
            delete node;
            node = next;
        }
    }
    live_.clear(); // 0xbb8e50
}

AllocationProfile* AllocationProfile::Current() { return current_; }
void AllocationProfile::Bind(AllocationProfile* profile) { current_ = profile; }
void AllocationProfile::Rename(const char* name) {
    if (current_) current_->root_->name.Assign(name);
}
void AllocationProfile::Suspend() {
    saved_ = current_;
    current_ = nullptr;
}
void AllocationProfile::Resume() { current_ = saved_; }

void AllocationProfile::Allocate(uintptr_t address, uint32_t bytes) {
    auto* p = current_;
    if (!p) return;
    p->events_[p->eventCount_++] = {address, bytes};
    if (p->depth_) p->frames_[p->depth_-1].bytes += bytes;
    if (p->eventCount_ == MaxEvents) {
        SuppressRecording pause;
        p->Commit(0);
    }
}

AllocationProfile::Node* AllocationProfile::Remove(uintptr_t address) {
    auto it = live_.find(address); // 0xbb9d30
    if (it == live_.end()) return nullptr;
    auto* node = it->second;
    live_.erase(it); // 0xbb9a70
    return node;
}

void AllocationProfile::Free(uintptr_t address, uint32_t bytes) {
    auto* p = current_;
    if (!p) return;
    for (unsigned i = p->eventCount_; i-- > 0;) {
        auto& e = p->events_[i];
        if (e.address != address) continue;
        if (e.bytes != bytes) {
            if (e.bytes) p->registry_.onMismatch_();
            continue;
        }
        if (p->depth_) {
            unsigned owner = p->depth_-1;
            while (owner && p->frames_[owner].first > i) --owner;
            p->frames_[owner].bytes -= e.bytes;
        }
        e.bytes = 0;
        return;
    }

    SuppressRecording pause;
    auto& registry = p->registry_;
    Lock lock(registry.mutex_);
    Node* node = p->Remove(address);
    if (!node) {
        for (auto* thread : registry.threads_) {
            if (thread != p && (node = thread->Remove(address))) break;
        }
    }
    if (!node) registry.earlyFrees_.insert(address); // 0xbb9e30
    for (; node; node = node->parent) node->bytes -= bytes;
}

void AllocationProfile::Begin(uint32_t site, uintptr_t key) {
    assert(depth_ < MaxDepth);
    frames_[depth_++] = {site, key, nullptr, eventCount_, 0};
}

void AllocationProfile::End(uintptr_t key) {
    SuppressRecording pause;
    while (depth_ && frames_[depth_-1].key != key) --depth_;
    if (!depth_) return;
    const auto& frame = frames_[depth_-1];
    if (!frame.bytes) {
        eventCount_ = frame.first;
    } else if (eventCount_ - frame.first <= 2 && depth_ >= 2 && !detailed_) {
        frames_[depth_-2].bytes += frame.bytes;
    } else {
        Commit(depth_-1);
    }
    --depth_;
}

void AllocationProfile::Commit(unsigned index) {
    // An event-buffer flush commits open descendants before their parents.
    if (index+1 < depth_) Commit(index+1);
    unsigned first = index;
    while (first && !frames_[first-1].node) --first;
    Node* node = first ? frames_[first-1].node : root_;
    auto& frame = frames_[index];
    {
        Lock lock(registry_.mutex_);
        for (unsigned j = first; j <= index; ++j) {
            auto& scope = frames_[j];
            auto* child = node->child;
            while (child && child->site != scope.site) child = child->sibling;
            if (!child) {
                child = new Node;
                child->site = scope.site;
                child->parent = node;
                child->sibling = node->child;
                node->child = child;
                // The x86 path caches only newly allocated nodes.
                scope.node = child;
            }
            node = child;
        }

        uint32_t total = 0;
        for (unsigned i = frame.first; i < eventCount_; ++i) {
            const auto& e = events_[i];
            if (!e.bytes) continue;
            if (registry_.earlyFrees_.erase(e.address)) continue; // 0xbb9ef0
            total += e.bytes;
            live_.emplace(e.address, node); // 0xbb99b0. Count duplicate keys but retain the first owner.
        }
        for (; node; node = node->parent) node->bytes += total;
    }
    eventCount_ = frame.first;
    frame.bytes = 0;
    for (unsigned j = index+1; j < depth_; ++j) frames_[j].first = eventCount_;
}

void AllocationProfile::PrepareSnapshot() {
    SuppressRecording pause;
    std::vector<Node*> stack;
    Push(stack, root_);
    while (!stack.empty()) {
        auto* first = stack.back();
        stack.pop_back();
        for (auto* node = first; node; node = node->sibling) {
            if (!node->bytes) continue;
            // Use the original pre-walk to assign stable IDs without narrowing
            // a native pointer. Zero denotes a missing parent.
            if (!node->id) {
                if (!registry_.nextId_) throw std::overflow_error("allocation profile ID limit");
                node->id = registry_.nextId_++;
            }
            if (node->child) Push(stack, node->child);
        }
    }
}

void AllocationProfiles::Write(Stream& stream) {
    SuppressRecording pause;
    Lock lock(mutex_);
    for (auto* thread : threads_) {
        thread->PrepareSnapshot();
        WriteNodes(stream, thread->root_);
    }
    stream.PutByte(0);
}

} // namespace gpg
