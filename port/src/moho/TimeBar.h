#pragma once
#include "gpg/DListNode.h"
#include "gpg/fastvector.h"
#include "gpg/TimedMutex.h"
#include <array>

namespace Moho {

class TimeBarScope;
struct TimeBarEntry {
    int64_t start,end;
    const char* name;
    uint32_t color;
};

struct STimeBarThreadInfo : gpg::DListNode {
    TimeBarScope* top=nullptr;
    uint32_t color=0xffffffffu;
    bool shown=false;
    ~STimeBarThreadInfo();                                                   // 0x519ad0
};

class TimeBar {
public:
    static TimeBar& Get();                                                    // 0x518ff0
    static STimeBarThreadInfo& Thread();                                      // 0x518ce0
    static void SetThreadColor(uint32_t);                                     // 0x519330
    static void Mark(const char* name);                                       // 0x519270
    // The original stores pointers. Names must remain valid until every
    // referencing entry and snapshot has expired.
    void Record(const TimeBarEntry&);                                         // 0x518c40
    void Snapshot(gpg::fastvector<TimeBarEntry>&,float seconds);             // 0x518d50
    void Clear();                                                             // 0x5196f0

    // New thread records originally point to themselves. The live scope
    // pass visits only records linked into this separate ring.
    static void ShowCurrentThread(bool visible);
private:
    friend class TimeBarScope;
    friend struct STimeBarThreadInfo;
    TimeBar()=default;
    ~TimeBar();
    void Append(const TimeBarEntry&);                                         // 0x519400
    gpg::TimedMutex mMutex;
    gpg::DListNode mThreads;
    static constexpr unsigned capacity=10000;
    std::array<TimeBarEntry,capacity> mEntries{};
    unsigned mFirst=0,mEnd=0;
};

// Scopes close on their creating thread in LIFO order. A nested scope
// interrupts its parent, which resumes at the nested scope's end time.
class TimeBarScope {
    friend class TimeBar;
    TimeBarScope* mParent;
    int64_t mStart;
    const char* mName;
public:
    explicit TimeBarScope(const char* name);                                  // 0x5190e0
    ~TimeBarScope();                                                          // 0x5191a0
    TimeBarScope(const TimeBarScope&)=delete;
    TimeBarScope& operator=(const TimeBarScope&)=delete;
};

} // namespace Moho
