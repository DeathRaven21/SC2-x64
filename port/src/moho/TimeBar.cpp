#include "TimeBar.h"
#include "GameTime.h"
#include <mutex>

namespace Moho {

TimeBar& TimeBar::Get() {
    static TimeBar bar;                                                       // 0x518b80
    return bar;
}
TimeBar::~TimeBar() { mThreads.Unlink(); }                                   // 0x519050

STimeBarThreadInfo::~STimeBarThreadInfo() {
    if (shown) {
        std::lock_guard lock(TimeBar::Get().mMutex);
        Unlink();
    }
}

STimeBarThreadInfo& TimeBar::Thread() {
    thread_local STimeBarThreadInfo thread;
    return thread;
}
void TimeBar::SetThreadColor(uint32_t color) {
    std::lock_guard lock(Get().mMutex);
    Thread().color=color;
}
void TimeBar::ShowCurrentThread(bool visible) {
    auto& bar=Get();
    std::lock_guard lock(bar.mMutex);
    Thread().shown=visible;
    if (visible) Thread().MoveToTailOf(&bar.mThreads);
    else Thread().Unlink();
}
void TimeBar::Mark(const char* name) {
    auto& bar=Get();
    auto tick=GameTicks();
    bar.Record({tick,tick,name,Thread().color});
}
void TimeBar::Record(const TimeBarEntry& entry) {
    std::lock_guard lock(mMutex);
    Append(entry);
}
void TimeBar::Append(const TimeBarEntry& entry) {
    // The cursor pair reserves a slot to distinguish empty and full.
    const unsigned next=(mEnd+1)%capacity;
    if (next==mFirst) mFirst=(mFirst+1)%capacity;
    mEntries[mEnd]=entry;
    mEnd=next;
}
void TimeBar::Clear() {
    std::lock_guard lock(mMutex);
    mFirst=mEnd=0;
}
void TimeBar::Snapshot(gpg::fastvector<TimeBarEntry>& out,float seconds) {
    const auto tick=GameTicks();
    std::lock_guard lock(mMutex);
    out.ResetStorage();
    for (auto* node=mThreads.mNext;node!=&mThreads;node=node->mNext) {
        auto* info=static_cast<STimeBarThreadInfo*>(node);
        if (auto* scope=info->top) {
            TimeBarEntry entry{scope->mStart,tick,scope->mName,info->color};
            out.InsertRange(out.end(),&entry,&entry+1);
        }
    }
    for (unsigned cursor=mEnd;cursor!=mFirst;) {
        cursor=(cursor+capacity-1)%capacity;
        const auto* entry=&mEntries[cursor];
        if (seconds>=0) {
            if (!gpg::time::gFrequency) gpg::time::TicksToMilliseconds(0);
            int64_t age=int64_t(uint64_t(tick)-uint64_t(entry->end));
            if (double(age)*gpg::time::gSecondsPerTick>double(seconds)) break;
        }
        out.InsertRange(out.end(),entry,entry+1);
    }
}

TimeBarScope::TimeBarScope(const char* name) : mName(name) {
    auto& bar=TimeBar::Get();
    auto& info=TimeBar::Thread();
    std::lock_guard lock(bar.mMutex);
    mParent=info.top;
    info.top=this;
    mStart=GameTicks();
    if (mParent) bar.Append({mParent->mStart,mStart,mParent->mName,info.color});
}

TimeBarScope::~TimeBarScope() {
    auto& bar=TimeBar::Get();
    auto& info=TimeBar::Thread();
    auto end=GameTicks();
    std::lock_guard lock(bar.mMutex);
    bar.Append({mStart,end,mName,info.color});
    if (mParent) mParent->mStart=end;
    info.top=mParent;
}

} // namespace Moho
