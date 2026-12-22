#include "SimSaveDriver.h"
#include "SimResume.h"
#include <stdexcept>

namespace Moho {
void SimSaveDriver::Hold() {
    Lock lock(mDriver.mCommandLock);
    ++mHolds;
}
void SimSaveDriver::MarkRelease() {
    mLastRelease=std::int64_t(std::uint64_t(mClock())-std::uint64_t(mDriver.mEpoch));
}
void SimSaveDriver::DropHold() {
    if (!--mHolds) MarkRelease();
}
void SimSaveDriver::Release() {
    Lock lock(mDriver.mCommandLock);
    DropHold();
    if (mDriver.mSignal) mDriver.mSignal();
}
std::int64_t SimSaveDriver::LastRelease() const {
    Lock lock(mDriver.mCommandLock);
    return mLastRelease;
}

Sim& SimSaveDriver::AcquireSim() {
    Lock lock(mDriver.mCommandLock);
    if (!mSim) throw std::logic_error("simulation unavailable");
    ++mAccess;
    mSynchronous=true;
    mChanged.wait(lock,[&] { return mPhase!=Stepping; });
    return *mSim;
}
void SimSaveDriver::ReleaseSim() {
    Lock lock(mDriver.mCommandLock);
    --mAccess;
}
void SimSaveDriver::SetPhase(Phase phase) {
    Lock lock(mDriver.mCommandLock);
    ChangePhase(phase);
}
void SimSaveDriver::ChangePhase(Phase phase) {
    mPhase=phase;
    mChanged.notify_all();
}
bool SimSaveDriver::CheckAvailable(unsigned next,unsigned available) {
    if ((available-next)&0x80000000u) return false;
    SetPhase(Ready);
    return true;
}
void SimSaveDriver::SetFramePending(bool pending) {
    Lock lock(mDriver.mCommandLock);
    mFramePending=pending;
}
bool SimSaveDriver::FramePending() const {
    Lock lock(mDriver.mCommandLock);
    return mFramePending || !mFrames.Empty();
}
void SimSaveDriver::Request(ISimSaveRequest& request) {
    Lock lock(mDriver.mCommandLock);
    QueueRequest(request);
}
void SimSaveDriver::Request(std::shared_ptr<ISimSaveRequest> request) {
    if (!request) throw std::invalid_argument("null simulation save request");
    Lock lock(mDriver.mCommandLock);
    QueueRequest(*request);
    mOwnedRequest=std::move(request);
}
void SimSaveDriver::QueueRequest(ISimSaveRequest& request) {
    if (mRequest) throw std::logic_error("simulation save already queued");
    mRequest=&request;
    mChanged.notify_all();
    ++mHolds;
}
bool SimSaveDriver::ReadyToSave() const {
    return mRequest && !mCompleted && !mWriting && (mPhase==Idle || mPhase==Ready);
}

void SimSaveDriver::Write(Lock& lock) {
    auto& request=*mRequest;
    mWriting=true;
    lock.unlock();
    SimSaveResult result;
    try {
        // IsOpEnded aborts the record without throwing. The driver reports
        // a successful operation even when the archive remains untouched.
        SIM_SaveGameRecord(request.Writer(),*mSim);
        result.success=true;
    } catch (const std::exception& e) {                                       // 0x86c666
        result.error=e.what();
    }
    lock.lock();                                                               // 0x86c696
    mWriting=false;
    mResult=std::move(result);
    DropHold();
    mCompleted=true;
    if (mDriver.mSignal) mDriver.mSignal();
}
bool SimSaveDriver::SavePending() {
    Lock lock(mDriver.mCommandLock);
    if (mSynchronous || !ReadyToSave()) return false;
    Write(lock);
    return true;
}

void SimSaveDriver::Poll(bool synchronous,const std::function<void()>& step) {
    PollLocked(synchronous,[&](Lock& lock) {
        lock.unlock();
        step();
        lock.lock();
    });
}

void SimSaveDriver::PollLocked(bool synchronous,const std::function<void(Lock&)>& step) {
    Lock lock(mDriver.mCommandLock);
    if (mCompleted) {
        auto result=mResult;                                                   // 0x86a320
        auto& request=*mRequest;
        auto owner=std::move(mOwnedRequest);
        mRequest=nullptr;
        mCompleted=false;
        lock.unlock();
        request.Complete(result);
        owner.reset();
        lock.lock();
    }
    bool local=synchronous || mAccess>0;
    if (local!=mSynchronous) {
        mSynchronous=local;
        mChanged.notify_all();
    }
    while (mSynchronous && !mFramePending && mFrames.Empty() && !mWriting) {
        if (ReadyToSave()) Write(lock);
        else if (mPhase==Ready) {
            step(lock);
            ChangePhase(Idle);
        } else break;
    }
}
} // namespace Moho
