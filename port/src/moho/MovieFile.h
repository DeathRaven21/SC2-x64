#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace Moho {

// The Win32 multi-reader submits Open, Read and Close requests in FIFO order.
// Size and Seek run immediately on the calling thread.
struct MovieFileHost {
    virtual ~MovieFileHost()=default;
    virtual void SetPriority(int)=0;
    virtual void* OpenRead(const char* path)=0;
    virtual bool Close(void*)=0;
    virtual bool Read(void*,void* target,std::uint32_t bytes,std::uint32_t& got)=0;
    virtual std::uint32_t Seek(void*,std::int32_t offset,unsigned origin)=0;
    virtual std::uint64_t Size(void*)=0;
};

class MovieFile;
class MovieFileQueue {
public:
    enum class Mode { Threaded, Manual };
    explicit MovieFileQueue(MovieFileHost& host,Mode mode=Mode::Threaded) : mHost(host),mMode(mode) {}
    static MovieFileQueue& Get();
    void Drain();
    unsigned Capacity() const;
    unsigned Pending() const;
    static unsigned NextCapacity(unsigned);

private:
    friend class MovieFile;
    enum class Action { Open, Read, Close };
    struct Request {
        Action op;
        MovieFile* reader;
        std::string path;
        void* target=nullptr;
        std::uint32_t size=0;
        void Execute(MovieFileHost&) const;
    };
    void Attach();
    void Detach();
    void Submit(Request);
    void Process();
    void Run();

    MovieFileHost& mHost;
    Mode mMode;
    std::mutex mLifetime;
    unsigned mReaders=0;
    mutable std::mutex mMutex;
    std::condition_variable mReady,mIdle;
    std::thread mThread;
    bool mStopping=false,mBusy=false;
    std::vector<std::unique_ptr<Request>> mSlots;
    unsigned mHead=0,mCount=0;
};

class MovieFile {
public:
    enum class Status : unsigned { Idle, Pending, Complete, Error };
    explicit MovieFile(MovieFileQueue& queue=MovieFileQueue::Get());
    ~MovieFile();
    MovieFile(const MovieFile&)=delete;
    MovieFile& operator=(const MovieFile&)=delete;
    void Open(const char*);
    void Close();
    // The destination must outlive the pending read.
    void Read(void* target,std::uint64_t bytes);
    Status OpenStatus() const { return mOpen; }
    Status CloseStatus() const { return mClose; }
    Status ReadStatus() const { return mRead; }
    std::uint64_t BytesRead() const { return mBytesRead; }
    std::uint64_t Seek(std::int64_t offset,unsigned origin);
    std::uint64_t Size() const;
    std::uint32_t TotalRead() const { return mTotal; }

private:
    friend class MovieFileQueue;
    MovieFileQueue& mQueue;
    std::atomic<void*> mFile{nullptr};
    std::atomic<Status> mOpen{Status::Idle},mClose{Status::Idle},mRead{Status::Idle};
    std::atomic<std::uint32_t> mBytesRead{0},mTotal{0};
};

} // namespace Moho
