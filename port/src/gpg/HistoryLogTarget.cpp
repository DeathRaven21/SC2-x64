// HistoryLogTarget (RTTI .?AVHistoryLogTarget@@, vtable 0x13a6aac).
#include "gpg/Log.h"
#include <list>
#include <atomic>
#include <sstream>

namespace {
class HistoryLogTarget final : public gpg::LogTarget {
    struct Entry {
        bool scope;                       // 0 = message, 1 = opened scope
        int depth;
        int category;
        std::string text;
    };
    std::mutex mMutex;
    std::list<Entry> mEntries;
    int mCount = 0;                       // messages only
    int mLimit = 100;
    int mReplays = 0;

    // 0xb7e700. Keep the prefix of scopes even when dropping its message.
    // A later entry at a shallower depth discards the obsolete scopes.
    void Trim() {
        if (mLimit < 0 || mReplays) return;
        int depth = 0;
        auto it = mEntries.begin();
        while (mCount > mLimit) {
            while (it->depth < depth) {
                it = mEntries.erase(std::prev(it));
                --depth;
            }
            if (it->scope) {
                ++depth;
                ++it;
            } else {
                it = mEntries.erase(it);
                --mCount;
            }
        }
    }

    // 0xb7e340 and normal exit of 0xb7e7c0. Reacquire on exceptional exits too.
    struct ReplayGuard {
        HistoryLogTarget& owner;
        std::unique_lock<std::mutex>& lock;
        ~ReplayGuard() {
            if (!lock.owns_lock()) lock.lock();
            if (--owner.mReplays == 0) owner.Trim();
        }
    };

public:
    HistoryLogTarget() { gpg::GetLogBuffer()->AddTarget(this); } // 0xb7e360

    void ResetLimit() {                   // 0xb7e480
        std::lock_guard<std::mutex> lock(mMutex);
        mLimit = 100;
        Trim();
    }

    void OnMessage(int category, const std::string& text,
                   const std::vector<std::string>& context, int previous) override { // 0xb7e4d0
        std::lock_guard<std::mutex> lock(mMutex);
        int depth = previous;
        for (; depth < static_cast<int>(context.size()); ++depth)
            mEntries.push_back({true, depth, category, context[depth]});
        mEntries.push_back({false, depth, category, text});
        ++mCount;
        Trim();
    }

    // 0xb7e7c0. Freeze both endpoints under lock. Only appends are allowed
    // during replay, and the loop never reads the tail's changing next link.
    void Replay(gpg::LogTarget& target) {
        std::unique_lock<std::mutex> lock(mMutex);
        if (mEntries.empty()) return;
        ++mReplays;
        ReplayGuard guard{*this, lock};
        auto it = mEntries.cbegin();
        const auto last = std::prev(mEntries.cend());
        lock.unlock();
        std::vector<std::string> scopes;
        int previous = 0;
        for (;;) {
            if (it->depth < static_cast<int>(scopes.size())) {
                scopes.resize(it->depth);
                previous = it->depth;
            }
            if (it->scope) scopes.push_back(it->text);
            else {
                target.OnMessage(it->category, it->text, scopes, previous);
                previous = it->depth;
            }
            if (it == last) break;
            ++it;
        }
    }
};

std::atomic<HistoryLogTarget*> history{nullptr}; // 0x18f31f8
}

namespace gpg {
void LOG_StartHistory() {                 // 0xb7e980
    static HistoryLogTarget target;
    if (history.exchange(&target)) target.ResetLimit();
}

bool LOG_ReplayHistory(LogTarget& target) { // 0xb7ea10
    auto* current = history.load();
    if (!current) return false;
    current->Replay(target);
    return true;
}

std::string LOG_HistoryText() {            // 0xb7ea30, native string in place of the 0xb92960 wrapper
    std::ostringstream stream;
    StreamLogTarget target(&stream, 0);
    LOG_ReplayHistory(target);
    return stream.str();
}
} // namespace gpg
