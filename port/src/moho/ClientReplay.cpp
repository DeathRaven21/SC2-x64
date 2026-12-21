#include "ClientReplay.h"
#include "ClientManager.h"
#include "gpg/Log.h"
#include <chrono>
#include <stdexcept>

namespace Moho {
using ReplayLock=std::unique_lock<std::recursive_mutex>;

CReplayClient* CClientManagerImpl::AddReplay(std::unique_ptr<gpg::Stream> stream,
                                              const BVIntSet& sources) {
    if (mClients.empty() || mClients[0]) throw std::logic_error("replay slot unavailable");
    auto client=std::make_unique<CReplayClient>(*this,std::move(stream),sources);
    auto result=client.get();
    mClients[0]=std::move(client);
    return result;
}

CReplayClient::CReplayClient(CClientManagerImpl& manager,std::unique_ptr<gpg::Stream> stream,
                             const BVIntSet& valid)
    : CClientBase(manager,"Replay",0,0,valid,255),mStream(std::move(stream)) {} // 0x5db4f0

CReplayClient::~CReplayClient() {                                            // 0x5dce20
    if (mWorker.joinable()) {
        {
            ReplayLock lock(mManager.mMutex);
            mStop=true;
            mChanged.notify_all();
        }
        mWorker.join();
    }
}

bool CReplayClient::Readable() {
    auto& source=*mStream;
    if (source.mReadPos!=source.mReadEnd) return true;
    char probe;
    if (!source.VirtReadNonBlocking(&probe,1)) return source.AtEnd();
    if (source.mReadPos!=source.mReadStart) --source.mReadPos;
    else source.VirtUnGetByte(probe);
    return true;
}

void CReplayClient::WaitForData() {
    ReplayLock lock(mManager.mMutex);
    while (!mStop) {
        mChanged.wait(lock,[&]{ return mWaiting || mStop; });
        if (mStop) return;
        if (Readable()) {
            mWaiting=false;
            mManager.Wake();
        } else {
            mChanged.wait_for(lock,std::chrono::milliseconds(100),[&]{ return mStop; });
        }
    }
}

void CReplayClient::Acknowledge(unsigned index,ClientBeat beat) {
    CMessage message(0x32,6);
    CMessageStream stream(message);
    stream.PutByte(1);
    stream.PutByte(index);
    stream.WriteUInt32(beat);
    Process(message);
}

void CReplayClient::Pump() {
    ReplayLock lock(mManager.mMutex);
    if (mWaiting || !mStream || BeatAfter(mQueuedBeat,mDispatchedBeat)) return;
    while (mReader.ReadNonBlocking(*mStream)) {
        if (mReader.Type()==1) {
            CMessageStream fields(mReader);
            mSourceValid=mValidCommandSources.Contains(std::uint8_t(fields.GetByte()));
        }
        if (!mReader.Type()) {
            Process(mReader);
            Acknowledge(mIndex,mQueuedBeat);
        } else if (mSourceValid) Process(mReader);
        mReader.Clear();
        if (BeatAfter(mQueuedBeat,mDispatchedBeat)) return;
    }
    // A short final header or payload is discarded. A length smaller than the
    // header cannot make progress, even if bytes follow it in the stream.
    if (mStream->AtEnd() || (mReader.Received()>=3 && mReader.Size()==3)) {
        mStream.reset();
        Process(CMessage(0x1e));
        CMessage advance(0,4);
        CMessageStream(advance).WriteUInt32(1);
        Process(advance);
        Eject();
        return;
    }
    if (!mWorker.joinable()) mWorker=std::thread(&CReplayClient::WaitForData,this);
    mWaiting=true;
    mChanged.notify_all();
}

void CReplayClient::Send(const CMessage& message) {
    ReplayLock lock(mManager.mMutex);
    CMessageStream input(message);
    unsigned beat;
    switch (message.Type()) {
    case 0:
        input.ReadUInt32(beat);
        if (auto* local=mManager.LocalClient())
            Acknowledge(local->mIndex,mLatestAckReceived[local->mIndex]+beat);
        Pump();
        break;
    case 0x33: Pump(); break;
    case 0x34: {
        Process(message);
        input.ReadUInt32(beat);
        CMessage dispatched(0x33,4);
        CMessageStream(dispatched).WriteUInt32(beat);
        Process(dispatched);
        break;
    }
    case 0x35: Process(message); break;
    default: break;
    }
    mManager.Wake();
}

void CReplayClient::Dump() const {                                           // 0x5dd7d0
    gpg::LOG_Printf("    CReplayClient 0x%08x:",unsigned(std::uintptr_t(this)));
    DumpFields();
    gpg::LOG_Printf("      mReplayBeat=%d",int(mReplayBeat));
}
} // namespace Moho
