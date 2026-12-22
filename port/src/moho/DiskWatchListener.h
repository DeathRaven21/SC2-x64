#pragma once
#include "gpg/DListNode.h"
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace Moho {

struct SDiskWatchEvent {
    std::string path;
    uint32_t action;
    uint64_t value;                                                          // +0x20
};

class CDiskWatchListener;
// The listener list belongs to the disk service. This part does not open
// directories or start an OS notification thread.
class CDiskWatchHost {
    friend class CDiskWatchListener;
    friend class CDiskWatchService;
    gpg::DListNode mListeners;
    std::recursive_mutex mMutex;
    void Attach(CDiskWatchListener&);                                         // 0x47f170
    void Detach(CDiskWatchListener&);                                         // 0x47f1e0
public:
    ~CDiskWatchHost();
    bool Empty() const { return mListeners.Empty(); }
    void Notify(const SDiskWatchEvent&);
};

class CDiskWatchListener : public gpg::DListNode {
    friend class CDiskWatchHost;
    CDiskWatchHost* mOwner = nullptr;
    std::vector<SDiskWatchEvent> mPending;
    std::vector<std::string> mPatterns;
protected:
    void StopListening() { if (mOwner) mOwner->Detach(*this); }
    virtual bool Matches(const SDiskWatchEvent&) const;                       // 0x47e480
    virtual void OnDiskEvent(const SDiskWatchEvent&);                          // 0x47e570
public:
    CDiskWatchListener(CDiskWatchHost*, const char* masks);                    // 0x47e2a0
    CDiskWatchListener(const CDiskWatchListener&) = delete;
    CDiskWatchListener& operator=(const CDiskWatchListener&) = delete;
    // 0x47f170 also attaches an unfiltered listener after construction.
    // Move it to the tail, even if it is already on this host.
    void Listen(CDiskWatchHost& host) {
        if (mOwner && mOwner!=&host) mOwner->Detach(*this);
        host.Attach(*this);
    }
    virtual ~CDiskWatchListener();                                            // 0x47e3c0
    void Notify(const SDiskWatchEvent&);                                      // 0x47e540
    std::vector<SDiskWatchEvent> TakeEvents();                                // 0x47e580
    bool HasEvents() const;                                                   // 0x47e610
};
} // namespace Moho
