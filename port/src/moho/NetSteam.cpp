#include "NetSteamWorker.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <algorithm>

namespace Moho {
namespace {
using Guard=std::lock_guard<std::recursive_mutex>;
using Filter=gpg::ZLibOutputFilterStream;
constexpr auto sendMode=gpg::Stream::ModeSend;
constexpr uint8_t closeMessage=0x71;
int64_t Micros(int ms) { return int64_t(ms)*1000; }
int64_t AddTime(int64_t a,int64_t b) { return int64_t(uint64_t(a)+uint64_t(b)); }
int64_t Difference(int64_t a,int64_t b) { return int64_t(uint64_t(a)-uint64_t(b)); }
} // namespace

int64_t SteamPeerHost::Ticks() const { return gpg::time::GetTicks(); }

CNetSteamConnector::CNetSteamConnector(SteamPeerHost& host,const SteamSettings& settings)
    : mHost(host),mSettings(settings),mPacketLog(settings.packetLog) {}
CNetSteamConnector::CNetSteamConnector(SteamPeerHost& host,int64_t epoch,const SteamSettings& settings)
    : CNetSteamConnector(host,settings) {
    mEpoch=epoch;
    mStart=host.Ticks();
}

int64_t CNetSteamConnector::Now() {
    auto elapsed=gpg::time::TicksToMicroseconds(Difference(mHost.Ticks(),mStart));
    int64_t time=AddTime(mEpoch,elapsed);
    mLast=time>mLast ? time : AddTime(mLast,1);
    return mLast;
}

CNetSteamConnection::CNetSteamConnection(CNetSteamConnector& owner,unsigned state,uint64_t id)
    : mOwner(owner),mId(id),mState(state) {
    for (auto& sample:mSent) sample.time=owner.mHost.Ticks();                 // 0x4a9630
    mWriteDigest.Init();
    mSendDigest.Init();
    mReceiveDigest.Init();
    mReadDigest.Init();
    if (owner.mSettings.compression==1) {
        mSendCompression=1;
        gpg::LOG_Printf("NET: using deflate compression for sends to %s[0x%08x].",
                        AddressString().c_str(),unsigned(uintptr_t(this)));
        mEncoder=std::make_unique<Filter>(mOutput,Filter::Deflate);
    } else if (!owner.mSettings.compression) {
        gpg::LOG_Printf("NET: using no compression for sends to %s[0x%08x].",
                        AddressString().c_str(),unsigned(uintptr_t(this)));
    }
}
CNetSteamConnection::~CNetSteamConnection() {
    for (auto& packet:mUnacked) mOwner.mPool.Recycle(std::move(packet));
    for (auto& packet:mEarly) mOwner.mPool.Recycle(std::move(packet));
    mSamples.Clear();                                                        // 0x4a9cc0
    gpg::LOG_Printf("Deleteing connection 0x%08x",unsigned(uintptr_t(this)));
}
uint32_t CNetSteamConnection::Address() const {
    SteamEndpoint endpoint{};
    return mOwner.mHost.Endpoint(mId,endpoint) ? endpoint.address : 0;
}
uint16_t CNetSteamConnection::Port() const {
    SteamEndpoint endpoint{};
    return mOwner.mHost.Endpoint(mId,endpoint) ? endpoint.port : 0;
}
float CNetSteamConnection::Latency() const {
    Guard guard(mOwner.mMutex);
    return mLatency;
}
float CNetSteamConnection::LastReceiveAge() const {
    Guard guard(mOwner.mMutex);
    if (!mLastReceive) return -1.0f;
    // FILD and FMUL with a single-precision multiplier, one final rounding.
    return float(double(Difference(mOwner.Now(),mLastReceive))*double(0.001f));
}

int64_t CNetSteamConnection::RetryDelay(int tries) const {
    auto& settings=mOwner.mSettings;
    return NetRetryDelay(mLatency,tries,settings.retryScale,settings.retryExtra,
                         settings.minRetry,settings.maxRetry);
}
int CNetSteamConnection::WaitFor(int64_t deadline) const {
    return std::max(0,int(int32_t(Difference(deadline,mOwner.Now())/1000)));
}
void CNetSteamConnection::Acknowledge(uint16_t sequence,int64_t time) {
    mAckSequence=sequence;
    if (!mDeadline) mDeadline=AddTime(time,Micros(mOwner.mSettings.ackDelay));
}
void CNetSteamConnection::Send(const CMessage& message) {
    Guard guard(mOwner.mMutex);
    if (mClosed) return;
    if (mEncoder) message.Write(*mEncoder);
    else message.Write(mOutput);
    if (!mDeadline) mDeadline=AddTime(mOwner.Now(),Micros(mOwner.mSettings.sendDelay));
    mDirty=true;
    mWritten+=message.Size();
    mWriteDigest.Update(message.Data(),message.Size());
    mOwner.mHost.Wake();
}
void CNetSteamConnection::CloseSend() {
    Guard guard(mOwner.mMutex);
    if (mClosed) return;
    if (mEncoder) {
        mEncoder->VirtClose(sendMode);
        mEncoder.reset();
    }
    mOutput.VirtClose(sendMode);
    mClosed=true;
    mDirty=false;
    mOwner.mHost.Wake();
}
void CNetSteamConnection::Disconnect() {
    Guard guard(mOwner.mMutex);
    gpg::LOG_Printf("Closing connection 0x%08x",unsigned(uintptr_t(this)));
    CMessage close(closeMessage);
    Dispatch(close);
    CloseSend();
    mDisconnected=true;
    mOwner.mHost.Wake();
}

void CNetSteamConnection::FlushInput() {
    if (mDisconnected || mInputClosed) return;
    if (mDecoder && !mDecoder->VirtFlush()) {
        gpg::LOG_Printf("Error decompressing data from %s: %s",AddressString().c_str(),"inflate failed");
        mInput.VirtClose(sendMode);
        mState=5;
        mInputClosed=true;
    }
    mInput.VirtFlush();
}
void CNetSteamConnection::DispatchInput() {
    std::unique_lock<std::recursive_mutex> lock(mOwner.mMutex);
    if (mEnd || mDisconnected) return;
    while (mReader.ReadNonBlocking(mInput)) {
        // The transport's own message 0x6f does not enter the payload digest.
        if (mReader.Type()!=0x6f) {
            mRead+=mReader.Size();
            mReadDigest.Update(mReader.Data(),mReader.Size());
        }
        lock.unlock();
        Dispatch(mReader);
        lock.lock();
        mReader.Clear();
        if (mDisconnected) return;
    }
    if (mInput.AtEnd()) {
        mEnd=true;
        Disconnect();
    }
}

CNetSteamConnection* CNetSteamConnector::Add(unsigned state,uint64_t id) {
    return &mConnections.emplace_back(*this,state,id);
}
CNetSteamConnection* CNetSteamConnector::Connect(uint64_t id) {
    Guard guard(mMutex);
    mHost.Wake();
    for (auto& c:mConnections) {
        // The search at 0x4ae0e2 compares only the low 32 bits of the Steam ID.
        if (uint32_t(c.mId)!=uint32_t(id)) continue;
        if (c.mState==0) {
            c.mState=2;
            return &c;
        }
        if (c.mState<=4) c.mState=5;
    }
    return Add(1,id);
}
bool CNetSteamConnector::Pending(uint64_t& id) {
    Guard guard(mMutex);
    for (auto& c:mConnections) if (!c.mState && !c.mDisconnected) {
        id=c.SteamId();
        return true;
    }
    return false;
}
void CNetSteamConnector::Reject(uint64_t id) {
    Guard guard(mMutex);
    for (auto& c:mConnections)
        if (uint32_t(c.mId)==uint32_t(id) && !c.mState && !c.mDisconnected) c.Disconnect();
}
void CNetSteamConnector::Send(const CMessage& message,INetConnection* connection) {
    Guard guard(mMutex);
    for (auto& c:mConnections) if (&c==connection) {
        c.Send(message);
        return;
    }
}
void CNetSteamConnector::Poll() {
    std::unique_lock<std::recursive_mutex> lock(mMutex);
    if (mPolling) return;
    mPolling=true;
    auto finish=[&] {
        if (!lock.owns_lock()) lock.lock();
        mPolling=false;
        if (mStopping) mHost.Wake();
    };
    try {
        for (auto it=mConnections.begin();it!=mConnections.end();) {
            if (it->mRemove) it=mConnections.erase(it);
            else (it++)->FlushInput();
        }
        // While polling, the worker can append connections but cannot
        // unlink one. Advance iterators under the lock and deliver outside.
        for (auto it=mConnections.begin();it!=mConnections.end();) {
            auto& peer=*it++;
            lock.unlock();
            peer.DispatchInput();
            lock.lock();
        }
    } catch (...) {
        finish();
        throw;
    }
    finish();
}
void CNetSteamConnector::Dispatch() {
    Guard guard(mMutex);
    bool ready=false;
    for (auto& c:mConnections) {
        if (!c.mClosed) {
            if (c.mEncoder) c.mEncoder->VirtFlush();
            c.mOutput.VirtFlush();
            c.mBuffered=c.mOutput.Buffered();
        }
        if (c.mBuffered) ready=true;
    }
    if (ready) mHost.Wake();
}
void CNetSteamConnector::SetEvent(void* event) {
    Guard guard(mMutex);
    mEvent=event;
    mHost.Wake();
}
NetStats CNetSteamConnector::GetStats(int ms) {
    Guard guard(mMutex);
    return mHistory.GetStats(uint64_t(Now()),uint64_t(Micros(ms)));
}

} // namespace Moho
