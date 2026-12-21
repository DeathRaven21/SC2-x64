#include "NetUDP.h"
#include "gpg/Str.h"
#include "gpg/Time.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
using Guard=std::lock_guard<std::recursive_mutex>;
using Filter=gpg::ZLibOutputFilterStream;
constexpr auto sendMode=gpg::Stream::ModeSend;
int64_t Micros(int ms) { return int64_t(ms)*1000; }
int64_t Plus(int64_t a,int64_t b) { return int64_t(uint64_t(a)+uint64_t(b)); }
int64_t Delta(int64_t a,int64_t b) { return int64_t(uint64_t(a)-uint64_t(b)); }
} // namespace

int64_t NetUDPHost::Ticks() const { return gpg::time::GetTicks(); }

CNetUDPConnector::CNetUDPConnector(NetUDPHost& host,NetSocket socket,void* socketEvent,
                                   int64_t epoch,const UDPSettings& settings)
    : mHost(host),mSocket(socket),mSocketEvent(socketEvent),mSettings(settings),
      mLog(settings.packetLog),mEpoch(epoch),mStart(host.Ticks()) {}

int64_t CNetUDPConnector::Now() {
    auto elapsed=gpg::time::TicksToMicroseconds(Delta(mHost.Ticks(),mStart));
    const int64_t time=Plus(mEpoch,elapsed);
    mLast=time>mLast ? time : Plus(mLast,1);
    return mLast;
}

CNetUDPConnection::CNetUDPConnection(CNetUDPConnector& owner,unsigned state,
                                     uint32_t address,uint16_t port)
    : mOwner(owner),mAddress(address),mPort(port),mState(state) {
    for (auto& sample:mSent) sample.time=owner.mHost.Ticks();
    mWriteDigest.Init();
    mSendDigest.Init();
    mReceiveDigest.Init();
    mReadDigest.Init();
    const int compression=int(owner.Protocol())==3 ? 0 : owner.mSettings.compression;
    if (compression==1) {
        mSendCompression=1;
        owner.mHost.Log(gpg::STR_Printf("NET: using deflate compression for sends to %s.",
                                       AddressString().c_str()).c_str());
        mEncoder=std::make_unique<Filter>(mOutput,Filter::Deflate);
    } else if (compression==0) {
        owner.mHost.Log(gpg::STR_Printf("NET: using no compression for sends to %s.",
                                       AddressString().c_str()).c_str());
    }
}

CNetUDPConnection::~CNetUDPConnection() {
    for (auto& packet:mUnacked) mOwner.mPool.Recycle(std::move(packet));
    for (auto& packet:mEarly) mOwner.mPool.Recycle(std::move(packet));
}

float CNetUDPConnection::Latency() const {
    Guard guard(mOwner.mMutex);
    return mLatency;
}

float CNetUDPConnection::LastReceiveAge() const {
    Guard guard(mOwner.mMutex);
    if (!mLastReceive) return -1.0f;
    return float(double(Delta(mOwner.Now(),mLastReceive))*double(0.001f));
}

std::string CNetUDPConnection::AddressString() const {
    return gpg::STR_Printf("%s:%d",NET_FormatAddress(mAddress).c_str(),int(mPort));
}

int64_t CNetUDPConnection::RetryDelay(int tries) const {
    auto& settings=mOwner.mSettings;
    return NetRetryDelay(mLatency,tries,settings.retryScale,settings.retryExtra,
                         settings.minRetry,settings.maxRetry);
}

int CNetUDPConnection::WaitFor(int64_t deadline) const {
    return std::max(0,int(int32_t(Delta(deadline,mOwner.Now())/1000)));
}

void CNetUDPConnection::Acknowledge(uint16_t sequence,int64_t time) {
    mAckSequence=sequence;
    if (!mDeadline) mDeadline=Plus(time,Micros(mOwner.mSettings.ackDelay));
}

int CNetUDPConnection::Backlog(int64_t now) {
    return NetBacklog(mBacklog,Delta(now,mLastSend),mOwner.mSettings.maxSendRate);
}

void CNetUDPConnection::Send(const CMessage& message) {
    Guard guard(mOwner.mMutex);
    if (mEncoder) message.Write(*mEncoder);
    else message.Write(mOutput);
    if (!mDeadline) mDeadline=Plus(mOwner.Now(),Micros(mOwner.mSettings.sendDelay));
    mDirty=true;
    mWritten+=message.Size();
    mWriteDigest.Update(message.Data(),message.Size());
    mOwner.Wake();
}

void CNetUDPConnection::CloseSend() {
    Guard guard(mOwner.mMutex);
    if (mClosed) return;
    if (mEncoder) {
        mEncoder->VirtClose(sendMode);
        mEncoder.reset();
    }
    mOutput.VirtClose(sendMode);
    mClosed=true;
    mDirty=false;
    mOwner.Wake();
}

void CNetUDPConnection::Disconnect() {
    Guard guard(mOwner.mMutex);
    CloseSend();
    mDisconnected=true;
    mOwner.Wake();
}

void CNetUDPConnection::DecoderError(const char* reason) {
    mOwner.mHost.Log(gpg::STR_Printf("Error decompressing data from %s: %s",
                                     AddressString().c_str(),reason).c_str());
    mInput.VirtClose(sendMode);
    mState=5;
    mInputClosed=true;
}

void CNetUDPConnection::FlushInput() {
    if (mDisconnected || mInputClosed) return;
    if (mDecoder && !mDecoder->VirtFlush()) DecoderError("inflate failed");
    mInput.VirtFlush();
}

void CNetUDPConnection::DispatchInput() {
    if (mEnd || mDisconnected) return;
    while (mReader.ReadNonBlocking(mInput)) {
        if (mReader.Type()!=0x6f) {
            mRead+=mReader.Size();
            mReadDigest.Update(mReader.Data(),mReader.Size());
        }
        Dispatch(mReader);
        mReader.Clear();
        if (mDisconnected) return;
    }
    if (mInput.AtEnd()) {
        mEnd=true;
        CMessage end(mState==5 ? 0x70 : 0x71);
        Dispatch(end);
    }
}

uint16_t CNetUDPConnector::LocalPort() const {
    Guard guard(mMutex);
    uint32_t address=0;
    uint16_t port=0;
    mHost.SocketName(mSocket,address,port);
    return port;
}

CNetUDPConnection* CNetUDPConnector::Add(unsigned state,uint32_t address,uint16_t port) {
    return &mConnections.emplace_back(*this,state,address,port);
}

CNetUDPConnection* CNetUDPConnector::Connect(uint32_t address,uint16_t port) {
    Guard guard(mMutex);
    Wake();
    for (auto& peer:mConnections) {
        if (peer.Address()!=address || peer.Port()!=port) continue;
        if (peer.mState==0) {
            peer.mState=2;
            return &peer;
        }
        if (peer.mState<=4) peer.mState=5;
    }
    return Add(1,address,port);
}

bool CNetUDPConnector::Pending(uint32_t& address,uint16_t& port) {
    Guard guard(mMutex);
    for (auto& peer:mConnections) if (!peer.mState && !peer.mDisconnected) {
        address=peer.Address();
        port=peer.Port();
        return true;
    }
    return false;
}

void CNetUDPConnector::Reject(uint32_t address,uint16_t port) {
    Guard guard(mMutex);
    for (auto& peer:mConnections) {
        if (peer.Address()==address && peer.Port()==port && !peer.mState && !peer.mDisconnected)
            peer.Disconnect();
    }
}

void CNetUDPConnector::Poll() {
    std::unique_lock<std::recursive_mutex> lock(mMutex);
    if (mPolling) return;
    mPolling=true;
    struct PollScope {
        std::unique_lock<std::recursive_mutex>& lock;
        bool& polling;
        ~PollScope() {
            if (!lock.owns_lock()) lock.lock();
            polling=false;
        }
    } scope{lock,mPolling};
    if (!mIncoming.empty()) {
        auto provider=mProvider.lock();
        while (!mIncoming.empty()) {
            auto item=std::move(mIncoming.front());
            mIncoming.pop_front();
            if (provider) {
                lock.unlock();
                provider->OnDatagram(LocalPort(),item.address,item.port,
                    item.packet->bytes.data()+1,item.packet->size-1);
                lock.lock();
            }
            mPool.Recycle(std::move(item.packet));
        }
    }
    for (auto it=mConnections.begin();it!=mConnections.end();) {
        if (it->mRemove) it=mConnections.erase(it);
        else (it++)->FlushInput();
    }
    // Deliver outside the lock so a receiver can enter connector methods.
    for (auto& peer:mConnections) {
        lock.unlock();
        peer.DispatchInput();
        lock.lock();
    }
    mPolling=false;
    if (mStopping) Wake();
}

void CNetUDPConnector::Dispatch() {
    Guard guard(mMutex);
    bool ready=false;
    for (auto& peer:mConnections) {
        if (!peer.mClosed) {
            if (peer.mEncoder) peer.mEncoder->VirtFlush();
            peer.mOutput.VirtFlush();
            peer.mBuffered=peer.mOutput.Buffered();
        }
        if (peer.mBuffered) ready=true;
    }
    if (ready) Wake();
}

void CNetUDPConnector::SetEvent(void* event) {
    Guard guard(mMutex);
    mEvent=event;
    Wake();
}

NetStats CNetUDPConnector::GetStats(int milliseconds) {
    Guard guard(mMutex);
    return mHistory.GetStats(uint64_t(Now()),uint64_t(Micros(milliseconds)));
}

void CNetUDPConnector::Prepare(gpg::fastvector<char>& packet) {
    packet.ResetStorage();
    packet.resize(1,8);
}

void CNetUDPConnector::Queue(uint32_t address,uint16_t port,const char* bytes,unsigned count) {
    Guard guard(mMutex);
    if (count>UDPPacket::Capacity) {
        mHost.Log(gpg::STR_Printf("Truncating NAT traversal packet from %d to %d bytes",
                                 int32_t(count),int(UDPPacket::Capacity)).c_str());
        count=UDPPacket::Capacity;
    }
    auto packet=mPool.Allocate();
    if (count) std::memcpy(packet->bytes.data(),bytes,count);
    packet->size=count;
    mOutgoing.push_back({std::move(packet),address,port});
    Wake();
}

} // namespace Moho
