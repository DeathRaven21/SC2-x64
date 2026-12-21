#pragma once
#include "SimDriver.h"
#include <condition_variable>
#include <mutex>
#include <string>

namespace gpg { class WriteArchive; }

namespace Moho {
struct SimSaveResult {
    bool success=false;
    std::string error;
};

class ISimSaveRequest {
public:
    virtual gpg::WriteArchive& Writer()=0;                                     // +0
    virtual void Complete(const SimSaveResult&)=0;                             // +4
protected:
    ~ISimSaveRequest()=default;
};

// The save-related portion of CSimDriver. The host owns one of these per
// driver and supplies the existing command mutex and wake event. A request
// remains borrowed until its completion callback begins on the host thread.
class SimSaveDriver {
public:
    enum Phase : unsigned { Idle=1, Ready=2, Stepping=3, Stopped=4 };
    SimSaveDriver(CSimDriver& driver,Sim& sim,CSimDriver::Clock clock=gpg::time::GetTicks)
        : mDriver(driver),mSim(sim),mClock(clock) {}

    void Request(ISimSaveRequest&);                                             // 0x86c830
    void Hold();                                                                // 0x86a350
    void Release();                                                             // 0x86a3c0
    Sim& AcquireSim();                                                          // 0x86c700
    void ReleaseSim();                                                          // 0x86c820
    void SetPhase(Phase);                                                       // 0x86c6e0
    bool CheckAvailable(unsigned next,unsigned available);                       // 0x86a440
    void SetFramePending(bool);
    bool FramePending() const;                                                  // 0x86a480

    // Worker entry in a threaded match. Call between beats. The host poll
    // below handles completion and may also run the save in synchronous mode.
    bool SavePending();
    void Poll(bool synchronous,const std::function<void()>& step);              // 0x86a120
    std::int64_t LastRelease() const;
private:
    using Lock=std::unique_lock<gpg::TimedMutex>;
    void DropHold();
    bool ReadyToSave() const;
    void Write(Lock&);                                                         // 0x86c600
    CSimDriver& mDriver;
    Sim& mSim;
    CSimDriver::Clock mClock;
    int mHolds=0;                                                              // +0x3c
    std::int64_t mLastRelease=0;                                               // +0x50
    std::condition_variable_any mChanged;                                      // +0x74
    Phase mPhase=Idle;                                                         // +0x98
    bool mFramePending=false;                                                  // +0xb8 nonzero
    bool mSynchronous=false;                                                   // +0xc0
    int mAccess=0;                                                             // +0xc4
    ISimSaveRequest* mRequest=nullptr;                                         // +0x148
    bool mCompleted=false;                                                     // +0x14c
    SimSaveResult mResult;                                                     // +0x150
    bool mWriting=false;
};
} // namespace Moho
