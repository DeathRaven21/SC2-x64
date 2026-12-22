#pragma once
#include "NetPacket.h"
#include "SimDriver.h"
#include "SimDriverInput.h"
#include "SimFrameQueue.h"
#include <condition_variable>
#include <mutex>
#include <string>

namespace gpg { class WriteArchive; }

namespace Moho {
class PrimBatcher;

struct SimSaveResult {
    bool success=false;
    std::string error;
};

class ISimSaveRequest {
public:
    virtual gpg::WriteArchive& Writer()=0;                                     // +0
    virtual void Complete(const SimSaveResult&)=0;                             // +4
    virtual ~ISimSaveRequest()=default;                                       // +8, 0xa76c70
};

// Wait uses the same auto-reset wake signal as CSimDriver::mSignal.
struct SimIssueHost {
    virtual void SetupWorker(const char* name,int priority)=0;
    virtual void Wait(unsigned milliseconds)=0;
protected:
    ~SimIssueHost()=default;
};

struct SimStepTiming {
    NetLatencyWindow samples;                                                  // +0x170
    unsigned over100=0,over500=0,over1000=0;                                  // +0x1e0..+0x1e8
    int speedLimit=10;                                                         // +0x1ec
};

bool LuaCollectionLimit(unsigned current,unsigned baseline,float multiplier);  // 0xed05c0
unsigned LuaAllocatedBytes(lua_State*);

// The host owns one save and frame handoff object per simulation
// driver and supplies the existing command mutex and wake event. The
// borrowed request form stays valid until callback delivery or teardown.
class SimSaveDriver {
public:
    enum Phase : unsigned { Starting=0, Idle=1, Ready=2, Stepping=3, Stopped=4, Failed=5 };
    SimSaveDriver(CSimDriver& driver,Sim& sim,CSimDriver::Clock clock=gpg::time::GetTicks)
        : mDriver(driver),mSim(&sim),mClock(clock) {}

    void Request(ISimSaveRequest&);                                             // 0x86c830
    // The owning form also releases an abandoned request at driver shutdown.
    void Request(std::shared_ptr<ISimSaveRequest>);
    void Hold();                                                                // 0x86a350
    void Release();                                                             // 0x86a3c0
    Sim& AcquireSim();                                                          // 0x86c700
    Sim& AcquireSim(MohoAppHost&);
    void ReleaseSim();                                                          // 0x86c820
    Phase State() const;
    void RunIssue(SimIssueHost&);                                              // 0x869c20
    void StopIssue();
    void SetPhase(Phase);                                                       // 0x86c6e0
    bool CheckAvailable(unsigned next,unsigned available);                       // 0x86a440
    // The host owns the manual-reset event. Its callback runs under the
    // command lock on each push and after removal of the final frame.
    using FrameEventCallback=std::function<void(void*,bool)>;
    void BindFrameEvent(void* event,FrameEventCallback);
    void* FrameEvent() const;                                                  // 0x868f50
    using Delay=std::function<void(unsigned)>;
    void Step(SimFramePublisher&,const Delay& delay={});                        // 0x86c110
    void Poll(SimFramePublisher&,const Delay& delay={});
    SimStepTiming Timing() const;
    void DrawTiming(PrimBatcher&) const;                                       // 0x86c8e0
    void DrawClients(PrimBatcher&,float x,float y,float anchorX,float anchorY) const; // 0x86ccc0
    unsigned NextBeat() const;
    void PublishFrame(SimFramePublisher&);                                     // 0x86c3c0
    SimFrameQueue::Frame TakeFrame(MohoAppHost&);                              // 0x86a4f0
    SimFrameQueue::Frame TryTakeFrame();
    unsigned PresentedBeat() const;
    void SetFramePending(bool);
    bool FramePending() const;                                                  // 0x86a480

    // Worker entry in a threaded match. Call between beats. The host poll
    // below handles completion and may also run the save in synchronous mode.
    bool SavePending();
    void Poll(bool synchronous,const std::function<void()>& step);              // 0x86a120
    std::int64_t LastRelease() const;
private:
    friend class SimDriverRuntime;
    SimSaveDriver(CSimDriver& driver,CSimDriver::Clock clock)
        : mDriver(driver),mClock(clock),mHolds(1),mPhase(Starting) {}
    using Lock=std::unique_lock<gpg::TimedMutex>;
    unsigned Issue(std::int64_t now);
    void MarkRelease();
    void ChangePhase(Phase);
    void QueueRequest(ISimSaveRequest&);
    void DropHold();
    void PollLocked(bool synchronous,const std::function<void(Lock&)>& step);
    void Step(Lock&,SimFramePublisher&,const Delay&);
    void CheckCollection(Lock&);
    void PublishFrame(Lock&,SimFramePublisher&);
    SimFrameQueue::Frame PopFrame();
    bool ReadyToSave() const;
    void Write(Lock&);                                                         // 0x86c600
    CSimDriver& mDriver;
    Sim* mSim=nullptr;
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
    unsigned mPresentedBeat=~0u;                                                // +0x1c
    bool mPaused=false;                                                         // +0x68
    SimFrameQueue mFrames;                                                     // +0x9c
    void* mFrameEvent=nullptr;                                                 // +0xbc
    FrameEventCallback mSetFrameEvent;
    InputSnapshot mInput;                                                      // +0x108
    unsigned mNextBeat=1;                                                      // +0x20
    SimStepTiming mTiming;
    unsigned mCollectionBase=0;
    lua_State* mCollectionState=nullptr;
    bool mStopIssue=false;                                                     // +0x58
    std::shared_ptr<ISimSaveRequest> mOwnedRequest;
};
} // namespace Moho
