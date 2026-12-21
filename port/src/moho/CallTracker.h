#pragma once
#include <cstdint>
#include <memory>
namespace gpg { class AllocationProfiles; class MemBufferStream; }

namespace Moho {

// The named mapping and mutex are shared with the original profiling
// tools. Tests supply an in-memory implementation of this interface.
struct CallTrackerHost {
    using Handle=std::uintptr_t;
    virtual Handle CreateMapping(const char* name,unsigned bytes,bool& exists)=0;
    virtual char* Map(Handle,unsigned bytes)=0;
    virtual Handle CreateMutexHandle(const wchar_t* name,unsigned& error)=0;
    virtual unsigned TryWait(Handle)=0;
    virtual void Release(Handle)=0;
    virtual void Close(Handle)=0;
    virtual void Unmap(char* base)=0;
protected:
    ~CallTrackerHost()=default;
};

class CallTracker {
public:
    static constexpr unsigned Capacity=0x80000;
    explicit CallTracker(gpg::AllocationProfiles&,CallTrackerHost* host=nullptr); // 0x5388f0
    ~CallTracker();                                                            // 0x538920
    CallTracker(const CallTracker&)=delete;
    CallTracker& operator=(const CallTracker&)=delete;
    bool Start();                                                              // 0x538950
    void Stop();                                                               // 0x538ac0
    void Tick(float elapsed);                                                  // 0x538b10
    float Interval() const { return mInterval; }
    float Remaining() const { return mRemaining; }
private:
    void OpenMapping();                                                        // 0x5389e0
    void CloseMapping();                                                       // 0x538af0
    gpg::AllocationProfiles& mProfiles;
    CallTrackerHost& mHost;
    float mInterval=1.f,mRemaining=0.f;
    CallTrackerHost::Handle mFile=0,mMutex=0;
    char* mView=nullptr;
    std::unique_ptr<gpg::MemBufferStream> mCapture;
};

} // namespace Moho
