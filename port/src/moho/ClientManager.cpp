#include "ClientManager.h"
#include "gpg/Log.h"
#include <algorithm>
#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace Moho {
namespace {
using Lock=std::lock_guard<std::recursive_mutex>;
std::int64_t EpochMicros() {
    FILETIME t;
    GetSystemTimeAsFileTime(&t);
    return std::int64_t((std::uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime)/10;
}
void Append(CMessage& msg,unsigned value) {
    msg.Append(reinterpret_cast<const char*>(&value),4);
}
}

CClientManagerImpl::CClientManagerImpl(unsigned count,int speed,bool allowChanges,
                                       std::weak_ptr<INetConnector> connector)
    : mClients(count),mConnector(std::move(connector)),mAckTimer{gpg::time::GetTicks()},
      mTimestampTimer{gpg::time::GetTicks()},mGameSpeed(speed),mAllowChanges(allowChanges),
      mHistoryTimer{gpg::time::GetTicks()},mWaitTimer{gpg::time::GetTicks()} {
    mEpochMicros=EpochMicros();
}
std::unique_ptr<IClientManager> CreateClientManager(unsigned count,int speed,bool allowChanges,
                                                   std::weak_ptr<INetConnector> connector) {
    return std::make_unique<CClientManagerImpl>(count,speed,allowChanges,std::move(connector));
}
CClientManagerImpl::~CClientManagerImpl() {
    // A network client unregisters from its borrowed connection here.
    for (auto& client:mClients) client.reset();
    if (auto connector=mConnector.lock()) connector->Release();
}

void CClientManagerImpl::ResetAck(unsigned index) {
    if (index>=mClients.size()) throw std::out_of_range("client index");
    if (index>=mAckBeats.size()) mAckBeats.resize(index+1);
    mAckBeats[index]=0;
}
CNullClient* CClientManagerImpl::AddNull(const char* name,unsigned index,unsigned id,unsigned source) {
    BVIntSet valid;
    valid.Add(source);
    ResetAck(index);
    auto client=std::make_unique<CNullClient>(*this,name,index,id,valid,source);
    auto result=client.get();
    mClients[index]=std::move(client);
    return result;
}
CClientBase* CClientManagerImpl::Client(unsigned i) const {
    return i<ClientCount() ? mClients[i].get() : nullptr;
}
CClientBase* CClientManagerImpl::FindClient(unsigned id) const {
    for (auto& c:mClients) if (c && c->mId==id) return c.get();
    return nullptr;
}

void CClientManagerImpl::Ready() {
    {
        Lock guard(mMutex);
        mWeAreReady=true;
        mWaitTimer.Reset();
    }
    Broadcast(CMessage(0x35));
}
bool CClientManagerImpl::EveryoneReady() const {
    Lock guard(mMutex);
    return mEveryoneIsReady;
}
void CClientManagerImpl::RequestGameSpeed(int speed) {
    if (!mAllowChanges) return;
    Lock guard(mMutex);
    CMessage message(0x38);
    Append(message,unsigned(mGameSpeedClock)+1);
    Append(message,unsigned(speed));
    Broadcast(message);
}
int CClientManagerImpl::EffectiveGameSpeed() const {
    Lock guard(mMutex);
    int speed=mGameSpeed;
    for (auto& c:mClients)
        if (c && c->Active()) speed=std::min(speed,c->mSpeedLimit);
    return speed;
}
int CClientManagerImpl::GameSpeed() const {
    Lock guard(mMutex);
    return mGameSpeed;
}
void CClientManagerImpl::ApplyGameSpeed(CClientBase& from,int clock,int speed) {
    if (clock<mGameSpeedClock || (clock==mGameSpeedClock && from.mIndex>=mGameSpeedRequester)) return;
    mGameSpeedClock=clock;
    mGameSpeedRequester=from.mIndex;
    mGameSpeed=speed;
    if (mEvents) mEvents->OnGameSpeed(from,speed);
}
void CClientManagerImpl::SetSpeedLimit(int speed) {
    Lock guard(mMutex);
    CMessage message(0x39);
    Append(message,unsigned(speed));
    Broadcast(message);
}
void CClientManagerImpl::Broadcast(const CMessage& message) {
    Lock guard(mMutex);
    for (auto& c:mClients) if (c) c->Send(message);
}
void CClientManagerImpl::SetEvent(void* event) {
    Lock guard(mMutex);
    if (auto connector=mConnector.lock()) connector->SetEvent(event);
    mEvent=event;
}
void CClientManagerImpl::Wake() const {
    if (!mPolling && mEvent) ::SetEvent(mEvent);
}
ClientBeat CClientManagerImpl::PartiallyQueuedBeat() const {
    Lock guard(mMutex);
    return mPartiallyQueuedBeat;
}
ClientBeat CClientManagerImpl::AvailableBeat() const {
    Lock guard(mMutex);
    return mAvailableBeat;
}
void CClientManagerImpl::Record(unsigned direction,int bytes) {
    mHistory.Record(direction,mHistoryTimer.ElapsedMicroseconds(),bytes);
}
NetStats CClientManagerImpl::GetStats(int durationMs) const {
    Lock guard(mMutex);
    return mHistory.GetStats(mHistoryTimer.ElapsedMicroseconds(),std::int64_t(durationMs)*1000);
}
std::int64_t CClientManagerImpl::Timestamp() {
    auto now=mEpochMicros+mTimestampTimer.ElapsedMicroseconds();
    mLastTimestamp=now>mLastTimestamp ? now : mLastTimestamp+1;
    return mLastTimestamp;
}
unsigned CClientManagerImpl::CountAckBits(unsigned mask) {
    unsigned bits=0;
    while (mask) { mask&=mask-1; ++bits; }
    return bits;
}

void CClientManagerImpl::Eject(CClientBase& who,ClientBeat beat) {
    CMessage message(0x36);
    const char index=char(who.mIndex);
    message.Append(&index,1);
    Append(message,beat);
    Broadcast(message);
    for (auto& c:mClients) if (c) c->RemoveRequester(who);
}
void CClientManagerImpl::RequestEject(CClientBase& from,unsigned target,ClientBeat after) {
    auto* c=Client(target);
    if (!c) {
        gpg::LOG_Printf("Ignoring eject request from %s for invalid client index %u",
                        from.mNickname.c_str(),target);
        return;
    }
    c->RequestEject(from,after);
    if (&from!=mLocal && mEvents) mEvents->OnEjectRequest(*c,from);
}
bool CClientManagerImpl::AnyQueued(ClientBeat beat) const {
    for (auto& c:mClients) if (c && c->Active() && c->HasQueued(beat)) return true;
    return false;
}
bool CClientManagerImpl::AllQueued(ClientBeat beat) const {
    for (auto& c:mClients) if (!c || !c->HasQueued(beat)) return false;
    return true;
}
bool CClientManagerImpl::AllAcknowledged(ClientBeat beat) const {
    for (auto& c:mClients) if (!c || !c->HasAcks(beat)) return false;
    return true;
}

ClientWait CClientManagerImpl::WaitStatus() const {
    Lock guard(mMutex);
    ClientWait out;
    if (!mWeAreReady) return out;
    if (!mEveryoneIsReady) out.mReason=ClientWait::Readiness;
    else if (BeatAfter(mAvailableBeat,mDispatchedBeat) || mPartiallyQueuedBeat==mDispatchedBeat)
        return out;
    else if (BeatAfter(mFullyQueuedBeat,mAvailableBeat)) out.mReason=ClientWait::Ack;
    else out.mReason=ClientWait::Data;
    out.mBeat=mAvailableBeat+1;
    for (unsigned i=0;i<ClientCount();++i) {
        auto* c=Client(i);
        if (!c || (out.mReason==ClientWait::Readiness && !c->mReady) ||
                  (out.mReason==ClientWait::Data && !c->HasQueued(out.mBeat)) ||
                  (out.mReason==ClientWait::Ack && !c->HasAcks(out.mBeat))) out.mClients.Add(i);
    }
    out.mMilliseconds=float(gpg::time::TicksToMilliseconds(mWaitTimer.ElapsedTicks()));
    return out;
}
} // namespace Moho
