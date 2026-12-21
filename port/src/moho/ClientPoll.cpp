#include "ClientManager.h"
#include "ClientConsole.h"
#include <algorithm>

namespace Moho {

void CClientManagerImpl::Received(unsigned index,ClientBeat beat) {
    std::lock_guard<std::recursive_mutex> guard(mMutex);
    if (index>=mAckBeats.size()) ResetAck(index);
    if (beat && !BeatAfter(beat,mAckBeats[index])) return;
    mAckBeats[index]=beat;
    mAckMask|=1u<<(index&31);
    if (BeatAfter(beat,mLatestRemote) && Client(index)!=LocalClient()) mLatestRemote=beat;
    if (!mAckPending) {
        mAckPending=true;
        mAckTimer.Reset();
    }
}

bool CClientManagerImpl::AwaitingRemote() const {
    for (unsigned i=0;i<ClientCount();++i) {
        auto* c=Client(i);
        if (c && c!=LocalClient() && c->Active() && i<mAckBeats.size() &&
            BeatBefore(mAckBeats[i],mLatestRemote)) return true;
    }
    return false;
}

// 0x5deaf0. A local send feeds back into Process under this same lock.
void CClientManagerImpl::Poll() {
    std::lock_guard<std::recursive_mutex> guard(mMutex);
    mPolling=true;
    struct Reset {
        bool& flag;
        ~Reset() { flag=false; }
    } reset{mPolling};
    auto connector=mConnector.lock();
    if (connector) connector->Poll();
    if (mAckPending && (gpg::time::TicksToMilliseconds(mAckTimer.ElapsedTicks())>ClientConsole::ReceivedBeatDelay ||
                        !AwaitingRemote())) {
        CMessage ack(0x32);
        CMessageStream stream(ack);
        stream.PutByte(CountAckBits(mAckMask));
        for (unsigned i=0;i<ClientCount() && i<mAckBeats.size();++i) {
            if ((mAckMask & (1u<<(i&31)))==0) continue;
            stream.PutByte(i);
            stream.WriteUInt32(mAckBeats[i]);
        }
        Broadcast(ack);
        mAckMask=0;
        mAckPending=false;
    }

    if (mWeAreReady && !mEveryoneIsReady)
        mEveryoneIsReady=std::all_of(mClients.begin(),mClients.end(),
            [](const auto& c){ return c && c->mReady; });

    // In the game a live local or replay client bounds these three scans.
    // During setup or after the final disconnect there may be no such bound.
    bool live=std::any_of(mClients.begin(),mClients.end(),
        [](const auto& c){ return c && !c->mEjectPending && !c->mEjected; });
    if (live) {
        if (AnyQueued(mPartiallyQueuedBeat+1)) {
            if (mPartiallyQueuedBeat==mDispatchedBeat) mWaitTimer.Reset();
            do ++mPartiallyQueuedBeat; while (AnyQueued(mPartiallyQueuedBeat+1));
        }
        if (AllQueued(mFullyQueuedBeat+1)) {
            if (mFullyQueuedBeat==mDispatchedBeat) mWaitTimer.Reset();
            do ++mFullyQueuedBeat; while (AllQueued(mFullyQueuedBeat+1));
        }
        if (AllAcknowledged(mAvailableBeat+1)) {
            do ++mAvailableBeat; while (AllAcknowledged(mAvailableBeat+1));
            CMessage message(0x34,4);
            CMessageStream(message).WriteUInt32(mAvailableBeat);
            Broadcast(message);
        }
    }

    auto wait=WaitStatus();
    if ((wait.mReason==ClientWait::Nothing || mWaitReported>wait.mMilliseconds) && mWaitReported!=0) {
        if (mEvents) mEvents->OnResume();
        mWaitReported=0;
    }
    if (wait.mReason!=ClientWait::Nothing && wait.mMilliseconds>=mWaitReported+5000) {
        mWaitReported=wait.mMilliseconds;
        if (mEvents) mEvents->OnWait(wait);
    }
    if (auto* first=Client(0)) first->AfterPoll();
}
} // namespace Moho
