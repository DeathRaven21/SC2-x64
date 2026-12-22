#pragma once
#include <atomic>
#include <cstdint>

namespace Moho {

// The movie player calls the decode operation on its worker. All other
// operations, including the status queries, are made by the controlling thread.
struct MovieDecodeSource {
    virtual ~MovieDecodeSource()=default;
    virtual int Decode()=0;
};

class MovieWorker;
struct MovieThreadHost {
    virtual ~MovieThreadHost()=default;
    virtual void* BeginSuspended(MovieWorker&,unsigned stackSize)=0;
    virtual void Priority(void*,int)=0;
    virtual void Resume(void*)=0;
    virtual bool Active(void*) const=0;
    virtual void SleepFor(unsigned ms)=0;
    // On return no callback may reference the worker or its source.
    virtual void Close(void*)=0;
};
MovieThreadHost& SystemMovieThreads();

class MovieWorker final {
public:
    explicit MovieWorker(MovieThreadHost& host=SystemMovieThreads()) : mHost(host) {}
    ~MovieWorker();
    MovieWorker(const MovieWorker&)=delete;
    MovieWorker& operator=(const MovieWorker&)=delete;

    void* Start(MovieDecodeSource*,int);
    void Stop() { mRequested=false; }                    // 0xa6eaf0
    bool Active() const;                                // 0xa6eb00
    void Close();                                       // 0xa6ea40
    unsigned Run();                                     // 0xa6eb20
    std::uint32_t Iterations() const { return mIterations; }
    bool Running() const { return mRunning; }
private:
    MovieThreadHost& mHost;
    void* mHandle=nullptr;
    MovieDecodeSource* mSource=nullptr;
    std::atomic<std::uint32_t> mIterations{0};
    std::atomic<bool> mRequested{false}, mRunning{false}, mClosing{false};
};

} // namespace Moho
