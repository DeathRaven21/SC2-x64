#include "NetSteam.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
using Filter=gpg::ZLibOutputFilterStream;
constexpr auto sendMode=gpg::Stream::ModeSend;
constexpr unsigned wireLimit=SteamPacket::Header+SteamPacket::MaxData;
} // namespace

void CNetSteamConnection::RemoteHeader(const SteamPacket& p) {
    std::memcpy(mPeerNonce.data(),p.bytes.data()+28,32);
    mRemoteTimestamp=p.Get<int64_t>(19);
    mReceiveCompression=uint8_t(p.bytes[27]);
}

bool CNetSteamConnection::ProcessConnect(const SteamPacket& p) {
    if (p.Get<int64_t>(19)<=mRemoteTimestamp) return true;
    mLastReceive=p.time;
    if (uint8_t(p.bytes[27])>=2) return true;
    if (mState==4) {
        mState=5;
        mInputClosed=true;
        mInput.VirtClose(sendMode);
        mOwner.Notify();
        return false;
    }
    if (mState<=3) {
        RemoteHeader(p);
        Acknowledge(p.Sequence(),p.time);
        if (mState==1 || mState==3) mState=2;
    }
    return true;
}

void CNetSteamConnection::ProcessAnswer(const SteamPacket& p) {
    // The version check is on CONNECT only. ANSWER echoes the local nonce.
    if (p.size!=92 || p.Get<int64_t>(19)<=mRemoteTimestamp ||
        std::memcmp(mNonce.data(),p.bytes.data()+60,32)!=0 ||
        uint8_t(p.bytes[27])>=2 || (mState!=1 && mState!=2)) return;
    MeasureLatency(p);
    mLastReceive=p.time;
    RemoteHeader(p);
    Establish();
    Acknowledge(p.Sequence(),p.time);
    mOwner.Notify();
}

void CNetSteamConnection::Establish() {
    mState=3;
    CMessage(0x6f).Write(mInput);
    if (mReceiveCompression==1) {
        gpg::LOG_Printf("NET: using deflate compression for receives from %s",AddressString().c_str());
        mDecoder=std::make_unique<Filter>(mInput,Filter::Inflate);
    } else if (!mReceiveCompression) {
        gpg::LOG_Printf("NET: using no compression for receives from %s",AddressString().c_str());
    }
}

void CNetSteamConnection::MeasureLatency(const SteamPacket& p) {
    uint16_t ack=p.AckNumber();
    const auto& sent=mSent[ack&127];
    if (!ack || sent.sequence!=ack) return;
    auto elapsed=int64_t(uint64_t(mOwner.mHost.Ticks())-uint64_t(sent.time));
    float sample=float(gpg::time::TicksToMilliseconds(elapsed));
    mSamples.Push(sample);
    mLatency=mSamples.Median();
    mPingInterval=2000000;
}

bool CNetSteamConnection::ProcessHeader(const SteamPacket& p) {
    switch (mState) {
    case 0: case 1: case 5: return false;
    case 2: Establish(); break;
    case 4: mState=3; break;
    }
    if (int16_t(mDataSequence-p.Expected())<0) return false;
    MeasureLatency(p);
    for (auto it=mUnacked.begin();it!=mUnacked.end();) {
        if (NetAcksData((*it)->DataNumber(),p.Expected(),p.Mask())) {
            mOwner.mPool.Recycle(std::move(*it));
            it=mUnacked.erase(it);
        } else ++it;
    }
    if (int16_t(p.Expected()-mRemoteExpected)>0) mRemoteExpected=p.Expected();
    return true;
}

void CNetSteamConnection::CloseInput() {
    if (mDecoder) {
        if (!mDecoder->VirtClose(sendMode)) {
            gpg::LOG_Printf("Error decompressing data from %s: %s",AddressString().c_str(),"inflate failed");
            mState=5;
        }
        mDecoder.reset();
    }
    mInput.VirtClose(sendMode);
    mInputClosed=true;
}

void CNetSteamConnection::DrainEarly() {
    bool delivered=false;
    while (!mEarly.empty()) {
        const auto& p=*mEarly.front();
        if (!mInputClosed) {
            if (mExpected!=p.DataNumber()) break;
            unsigned size=p.Length();
            if (!size) CloseInput();
            else {
                mReceivedBytes+=size;
                mReceiveDigest.Update(p.Payload(),size);
                if (mDecoder) {
                    if (!mDecoder->WriteBlock(p.Payload(),size)) {
                        gpg::LOG_Printf("Error decompressing data from %s: %s",AddressString().c_str(),
                                        "inflate failed");
                        mDecoder.reset();
                        mInput.VirtClose(sendMode);
                        mState=5;
                        mInputClosed=true;
                    }
                } else mInput.WriteBlock(p.Payload(),size);
            }
            ++mExpected;
            delivered=true;
        }
        mOwner.mPool.Recycle(std::move(mEarly.front()));
        mEarly.pop_front();
    }
    mReceiveMask=0;
    for (const auto& p:mEarly)
        mReceiveMask|=1u<<((p->DataNumber()-mExpected-1)&31);
    if (delivered) mOwner.Notify();
}

void CNetSteamConnection::ProcessData(SteamPacket::Ptr& p) {
    if (!ProcessHeader(*p)) return;
    // Even a duplicate or an out-of-window data packet schedules an ACK.
    Acknowledge(p->Sequence(),p->time);
    uint16_t number=p->DataNumber();
    int distance=int16_t(number-mExpected);
    if (distance<0 || distance>32) return;
    auto it=mEarly.begin();
    for (;it!=mEarly.end();++it) {
        if (number==(*it)->DataNumber()) return;
        if (int16_t(number-(*it)->DataNumber())<0) break;
    }
    mLastReceive=p->time;
    mEarly.insert(it,std::move(p));
    DrainEarly();
}

void CNetSteamConnection::ProcessControl(const SteamPacket& p) {
    if (!ProcessHeader(p)) return;
    mLastReceive=p.time;
    if (p.Type()==SteamPacket::Ping) Acknowledge(p.Sequence(),p.time);
    if (p.Type()==SteamPacket::Disconnect && !mInputClosed) {
        mState=5;
        CloseInput();
        mOwner.Notify();
    }
}

void CNetSteamConnector::ProcessConnect(uint64_t id,const SteamPacket& p) {
    if (p.size!=60 || p.Get<uint32_t>(15)!=SteamPacket::Protocol) return;
    // The handshake compares both halves. Later traffic matches the account ID.
    for (auto& c:mConnections)
        if (c.SteamId()==id && c.mState<5 && c.ProcessConnect(p)) return;
    if (!mStopping) {
        Add(0,id)->ProcessConnect(p);
        Notify();
    }
}

void CNetSteamConnector::ReceivePackets() {
    auto p=mPool.Allocate();
    for (;;) {
        unsigned pending=0;
        if (!mHost.Available(pending)) break;
        uint64_t id=0;
        unsigned size=0;
        if (!mHost.Read(id,p->bytes.data(),wireLimit,size)) break;
        p->size=size;
        p->time=Now();
        Record(1,p->time,int(size));
        // 0x4ad83c passes the Read result (1), not the wire length, to
        // the packet logger. Traffic statistics above use the full size.
        if (mLogging) mPacketLog.Write(*this,true,p->time,uint32_t(id),0,p->bytes.data(),1);
        if (size<SteamPacket::Header || size>wireLimit || p->Type()>=8 ||
            size!=p->Length()+SteamPacket::Header) continue;
        if (p->Type()==SteamPacket::Connect) {
            ProcessConnect(id,*p);
            continue;
        }
        for (auto& c:mConnections) {
            if (uint32_t(c.mId)!=uint32_t(id) || c.mState>=5) continue;
            switch (p->Type()) {
            case SteamPacket::Answer: c.ProcessAnswer(*p); break;
            case SteamPacket::Data: c.ProcessData(p); break;
            case SteamPacket::Ack: case SteamPacket::Ping: case SteamPacket::Disconnect:
                c.ProcessControl(*p);
                break;
            }
            break;
        }
        if (!p) p=mPool.Allocate();
    }
    mPool.Recycle(std::move(p));
}

unsigned CNetSteamConnector::SendPackets() {
    auto now=Now();
    unsigned delay=5;
    for (auto& c:mConnections) {
        for (;;) {
            int backlog=c.Backlog(now);
            if (backlog>mSettings.maxBacklog) {
                if (mSettings.maxSendRate>0) {
                    uint32_t excess=uint32_t(backlog)-uint32_t(mSettings.maxBacklog);
                    delay=std::min(delay,unsigned(int32_t(excess*1000)/mSettings.maxSendRate));
                }
                break;
            }
            auto before=c.mNextSequence;
            unsigned wait=unsigned(c.SendData());
            if (wait && delay) {
                delay=std::min(delay,wait);
                break;
            }
            // A positive sub-millisecond interval rounds down to zero.
            // Let Now() reach the deadline unless a full window requires
            // an ACK or an earlier peer already requested an immediate poll.
            const bool blocked=int16_t(c.mDataSequence-c.mRemoteExpected)>32 &&
                (c.mBuffered || c.mOutput.Buffered()>SteamPacket::MaxData);
            if (before==c.mNextSequence && (!delay || blocked)) {
                if (!wait) delay=0;
                break;
            }
        }
    }
    return delay;
}

} // namespace Moho
