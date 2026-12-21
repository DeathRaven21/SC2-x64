#include "ClientManager.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
using Lock=std::lock_guard<std::recursive_mutex>;
void SwitchSource(gpg::Stream& out,unsigned& current,unsigned next) {          // 0x5dbf30
    if (current==next) return;
    CMessage message(1,1);
    *message.Payload()=char(next);
    message.Write(out);
    current=next;
}
void BroadcastBeat(CClientManagerImpl& manager,unsigned type,ClientBeat beat) {
    CMessage message(std::uint8_t(type),4);
    CMessageStream stream(message);
    stream.WriteUInt32(beat);
    manager.Broadcast(message);
}
}

CLocalClient* CClientManagerImpl::AddLocal(const char* name,unsigned index,unsigned id,unsigned source) {
    BVIntSet valid;
    valid.Add(source);
    ResetAck(index);
    auto client=std::make_unique<CLocalClient>(*this,name,index,id,valid,source);
    auto result=client.get();
    mClients[index]=std::move(client);
    mLocal=result;
    return result;
}
void CLocalClient::Send(const CMessage& message) {
    Lock guard(mManager.mMutex);
    Process(message);
    mManager.Wake();
}
void CLocalClient::Dump() const {
    gpg::LOG_Printf("    CLocalClient 0x%08x:",unsigned(std::uintptr_t(this)));
    DumpFields();
}

// 0x5db9c0. Callers serialize Process with the manager's recursive lock.
// Commands are queued verbatim. Control packets take effect immediately.
void CClientBase::Process(const CMessage& message) {
    CMessageStream input(message);
    auto read=[&]() { unsigned v; input.ReadUInt32(v); return v; };
    auto type=message.Type();
    if (type<0x32) {
        if (!type) {
            mQueuedBeat+=read();
            mManager.Received(mIndex,mQueuedBeat);
        }
        message.Write(mPipe);
        return;
    }
    switch (type) {
    case 0x32: {
        int count=input.GetByte();
        for (int i=0;i<count;++i) {
            unsigned index=std::uint8_t(input.GetByte());
            auto beat=read();
            if (index>=mLatestAckReceived.size()) {
                gpg::LOG_Printf("CClientBase::Process(): ignoring ACK from client %d for invalid client %d.",
                                int(mIndex),int(index));
                return;
            }
            auto& last=mLatestAckReceived[index];
            if (BeatAfter(beat,last)) last=beat;
        }
        break;
    }
    case 0x33: {
        auto beat=read();
        if (BeatBefore(beat,mLatestBeatDispatchedRemote))
            gpg::LOG_Printf("CClientBase::Process(): ignoring out of sequence DISPATCHED message from client %d (beat=%d, prev=%d)",
                            int(mIndex),int(beat),int(mLatestBeatDispatchedRemote));
        else mLatestBeatDispatchedRemote=beat;
        break;
    }
    case 0x34: {
        auto beat=read();
        if (BeatBefore(beat,mAvailableBeatRemote))
            gpg::LOG_Printf("CClientBase::Process(): ignoring out of sequence AVAILABLE message from client %d (beat=%d, prev=%d)",
                            int(mIndex),int(beat),int(mAvailableBeatRemote));
        else mAvailableBeatRemote=beat;
        break;
    }
    case 0x35: mReady=true; break;
    case 0x36: {
        unsigned index=std::uint8_t(input.GetByte());
        mManager.RequestEject(*this,index,read());
        break;
    }
    case 0x37:
        if (mManager.mEvents) {
            auto bytes=gpg::CopyMemBuffer(message.Payload(),message.PayloadSize());
            mManager.mEvents->OnPayload(*this,bytes);
        }
        break;
    case 0x38: {
        int clock=int(read());
        int speed=int(read());
        if (mManager.mAllowChanges) mManager.ApplyGameSpeed(*this,clock,speed);
        break;
    }
    case 0x39: mSpeedLimit=int(read()); break;
    case 0x70:
    case 0x71:
        Eject();
        if (mManager.mEvents) mManager.mEvents->OnDisconnected(*this);
        mManager.mLastDisconnectedId=mId;
        break;
    default:
        gpg::LOG_Printf("CClientBase::Queue(): Ignoring message type %d",int(type));
    }
}

// 0x5dbfd0. A source change controls which player's commands the simulation
// receives. After an unauthorized source or a quit, ordinary commands stay
// suppressed for the remainder of this call, even across a valid switch.
void CClientBase::DispatchUntil(ClientBeat target,unsigned& source,gpg::Stream& out) {
    if (mEjected) return;
    bool forward=mCommandSource!=255;
    if (forward) SwitchSource(out,source,mCommandSource);
    mPipe.VirtFlush();
    CMessage message(0);
    while (BeatBefore(mDispatchedBeat,target)) {
        if (mEjectPending && !BeatBefore(mDispatchedBeat,EjectBeat())) {
            CMessage quit(2);
            for (auto i=mValidCommandSources.GetNext(~0u);i!=mValidCommandSources.Max();
                 i=mValidCommandSources.GetNext(i)) {
                SwitchSource(out,source,i);
                quit.Write(out);
            }
            mValidCommandSources.mFirstWord=0;
            mValidCommandSources.ResetStorage();
            mEjected=true;
            return;
        }
        if (!message.Read(mPipe)) return;
        CMessageStream input(message);
        if (!message.Type()) {
            unsigned delta;
            input.ReadUInt32(delta);
            mDispatchedBeat+=delta;
        } else if (message.Type()==1) {
            unsigned next=std::uint8_t(input.GetByte());
            if (mValidCommandSources.Contains(next)) {
                mCommandSource=next;
                SwitchSource(out,source,next);
            } else {
                gpg::LOG_Printf("Client %d:%s claiming command source %d, but not authorized for it.",
                                int(mIndex),mNickname.c_str(),int(next));
                forward=false;
                mCommandSource=255;
            }
        } else if (forward) {
            message.Write(out);
            if (message.Type()==2) {
                mValidCommandSources.Remove(mCommandSource);
                forward=false;
                mCommandSource=255;
            }
        }
    }
}

// 0x5df390. The callbacks receive a single step, including when one client
// has supplied a single advance covering several consecutive steps.
void CClientManagerImpl::DispatchBeat(ClientBeat beat) {
    {
        Lock guard(mMutex);
        for (auto& c:mClients) if (c) c->DispatchUntil(beat,mCommandSource,mPipe);
        BroadcastBeat(*this,0x33,beat);
        ++mDispatchedBeat;
    }
    mPipe.VirtFlush();
    CMessage command(0);
    while (mPipe.Buffered() && command.Read(mPipe)) Dispatch(command);
    command.Reset(0,4);
    CMessageStream(command).WriteUInt32(1);
    Dispatch(command);
    if (mDispatchedBeat==mAvailableBeat) mWaitTimer.Reset();
}

void CClientManagerImpl::NotifyLocal() {
    if (auto* c=LocalClient()) c->Send(CMessage(0x1d));
}
void CClientManagerImpl::EjectOthers() {
    Lock guard(mMutex);
    for (auto& c:mClients) if (c && c.get()!=mLocal) c->Eject();
    Broadcast(CMessage(0x1e));
}
} // namespace Moho
