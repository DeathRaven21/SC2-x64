#include "MovieFile.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Moho {

void MovieFileQueue::Attach() { // 0xa6f1c0
    std::lock_guard guard(mLifetime);
    if (!mReaders && mMode==Mode::Threaded) {
        mStopping=false;
        mThread=std::thread(&MovieFileQueue::Run,this);
    }
    ++mReaders;
}

void MovieFileQueue::Detach() { // 0xa6f290, 0xa6faf0
    std::lock_guard guard(mLifetime);
    if (--mReaders) return;
    if (mThread.joinable()) {
        {
            std::lock_guard lock(mMutex);
            mStopping=true;
        }
        mReady.notify_one();
        mThread.join();
    }
    std::lock_guard lock(mMutex);
    decltype(mSlots){}.swap(mSlots);
    mHead=mCount=0;
}

unsigned MovieFileQueue::Capacity() const {
    std::lock_guard lock(mMutex);
    return unsigned(mSlots.size());
}

unsigned MovieFileQueue::Pending() const {
    std::lock_guard lock(mMutex);
    return mCount;
}

unsigned MovieFileQueue::NextCapacity(unsigned n) { // 0xa6fb90
    constexpr unsigned limit=0xffffffffu/24;
    if (n>=limit) throw std::length_error("deque<T> too long");
    unsigned inc=std::max(8u,n/2);
    return n+(inc<=limit-n ? inc : 1);
}

void MovieFileQueue::Submit(Request request) { // 0xa6fa70
    {
        std::lock_guard lock(mMutex);
        unsigned capacity=unsigned(mSlots.size());
        if (mCount+1>=capacity) {
            unsigned next=NextCapacity(capacity);
            // Single-record blocks. The old head stays at its current index
            // even when the prefix needs to be split across the enlarged map.
            decltype(mSlots) slots(next);
            for (unsigned i=0;i<capacity;++i)
                slots[(mHead+i)%next]=std::move(mSlots[(mHead+i)%capacity]);
            mSlots.swap(slots);
            capacity=next;
        }
        auto& slot=mSlots[(mHead+mCount)%capacity];
        if (!slot) slot=std::make_unique<Request>();
        *slot=std::move(request);
        ++mCount;
    }
    mReady.notify_one();
}

void MovieFileQueue::Request::Execute(MovieFileHost& host) const { // 0xa6f42f
    using Status=MovieFile::Status;
    switch (op) {
    case Action::Open:
        reader->mFile=host.OpenRead(path.c_str());
        reader->mOpen=reader->mFile ? Status::Complete : Status::Error;
        break;
    case Action::Read: {
        std::uint32_t got=reader->mBytesRead;
        bool ok=host.Read(reader->mFile,target,size,got);
        reader->mBytesRead=got;
        if (ok) reader->mTotal+=got;
        reader->mRead=ok ? Status::Complete : Status::Error;
        break;
    }
    case Action::Close:
        reader->mClose=host.Close(reader->mFile) ? Status::Complete : Status::Error;
        break;
    }
}

void MovieFileQueue::Process() {
    std::unique_lock lock(mMutex);
    mBusy=true;
    while (mCount) {
        Request request=std::move(*mSlots[mHead]);
        if (++mHead==mSlots.size()) mHead=0;
        if (!--mCount) mHead=0;
        lock.unlock();
        request.Execute(mHost);
        lock.lock();
    }
    mBusy=false;
    mIdle.notify_all();
}

void MovieFileQueue::Run() { // 0xa6f360
    mHost.SetPriority(1);
    std::unique_lock lock(mMutex);
    for (;;) {
        mReady.wait(lock,[this]{ return mCount || mStopping; });
        if (!mCount && mStopping) return;
        lock.unlock();
        Process();
        lock.lock();
    }
}

void MovieFileQueue::Drain() {
    if (mMode==Mode::Manual) {
        Process();
        return;
    }
    std::unique_lock lock(mMutex);
    mIdle.wait(lock,[this]{ return !mCount && !mBusy; });
}

MovieFile::MovieFile(MovieFileQueue& q) : mQueue(q) { mQueue.Attach(); } // 0xa6f4f0
MovieFile::~MovieFile() { // 0xa6f5a0
    // Keep borrowed destinations and status storage alive through completion.
    mQueue.Drain();
    // A provider interrupted during startup can release a reader without
    // submitting the normal close. Keep the OS handle owned in that case.
    if (mOpen==Status::Complete && mClose==Status::Idle) {
        mQueue.mHost.Close(mFile);
    }
    mQueue.Detach();
}

void MovieFile::Open(const char* path) { // 0xa6f5d0
    mRead=Status::Idle;
    mClose=Status::Idle;
    mBytesRead=0;
    mOpen=Status::Pending;
    mQueue.Submit({MovieFileQueue::Action::Open,this,path});
}

void MovieFile::Close() { // 0xa6f630
    mClose=Status::Pending;
    mQueue.Submit({MovieFileQueue::Action::Close,this,{}});
}

void MovieFile::Read(void* target,std::uint64_t bytes) { // 0xa6f690
    mRead=Status::Pending;
    mQueue.Submit({MovieFileQueue::Action::Read,this,{},target,std::uint32_t(bytes)});
}

std::uint64_t MovieFile::Seek(std::int64_t offset,unsigned origin) { // 0xa6f740
    auto& host=mQueue.mHost;
    auto start=host.Seek(mFile,0,1);
    auto end=host.Seek(mFile,std::int32_t(offset),origin>2 ? 0 : origin);
    // The game reports the unsigned low-word difference, even for a rewind.
    return end==0xffffffffu ? 0 : std::uint32_t(end-start);
}

std::uint64_t MovieFile::Size() const { return mQueue.mHost.Size(mFile); } // 0xa6f7b0
} // namespace Moho
