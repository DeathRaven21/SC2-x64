#include "NetUDP.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
using PacketPtr=UDPPacket::Ptr;
constexpr int64_t second=1000000;
int64_t Plus(int64_t a,int64_t b) { return int64_t(uint64_t(a)+uint64_t(b)); }
int64_t Elapsed(int64_t a,int64_t b) { return int64_t(uint64_t(a)-uint64_t(b)); }
} // namespace

bool CNetUDPConnection::Ready(int64_t now) {
    if (int16_t(mDataSequence-mRemoteExpected)>32) return false;
    if (mOutput.AtEnd() && !mSentEnd) {
        if (int(mOwner.Protocol())!=3) return true;
        mSentEnd=true;
        return false;
    }
    if (now<=mDeadline && !mBuffered && now<Plus(mLastActivity,mPingInterval))
        return mOutput.Buffered()>=UDPPacket::MaxData;
    if (mDirty) {
        if (mEncoder) mEncoder->VirtFlush();
        mOutput.VirtFlush();
        mDirty=false;
    }
    return mOutput.Buffered()!=0;
}

PacketPtr CNetUDPConnection::Packet(uint8_t type,unsigned size,bool window) {
    if (size>UDPPacket::Capacity-UDPPacket::Header) throw std::length_error("UDP packet payload");
    auto packet=mOwner.mPool.Allocate();
    packet->tries=0;
    packet->size=UDPPacket::Header+size;
    packet->bytes[0]=char(type);
    packet->Put<uint32_t>(1,window ? mReceiveMask : 0);
    packet->Put<uint16_t>(9,window ? mDataSequence : 0);
    packet->Put<uint16_t>(11,window ? mExpected : 0);
    packet->Put<uint16_t>(13,uint16_t(size));
    return packet;
}
PacketPtr CNetUDPConnection::Handshake(bool answer) {
    auto p=Packet(answer ? UDPPacket::Answer : UDPPacket::Connect,answer ? 77 : 45,false);
    p->Put<uint32_t>(15,UDPPacket::Protocol);
    p->Put<int64_t>(19,mOwner.Now());
    p->bytes[27]=char(mSendCompression);
    std::memcpy(p->bytes.data()+28,mNonce.data(),32);
    if (answer) std::memcpy(p->bytes.data()+60,mPeerNonce.data(),32);
    return p;
}
PacketPtr CNetUDPConnection::DataPacket() {
    unsigned n=std::min(mOutput.Buffered(),UDPPacket::MaxData);
    auto p=Packet(UDPPacket::Data,n,true);
    if (!n) mSentEnd=true;
    else {
        mOutput.ReadBlock(p->Payload(),n);
        mBuffered-=std::min(mBuffered,n);
        mSentBytes+=n;
        mSendDigest.Update(p->Payload(),n);
    }
    ++mDataSequence;
    return p;
}

void CNetUDPConnection::Transmit(PacketPtr packet) {
    uint16_t sequence=mNextSequence;
    packet->Put(5,sequence);
    packet->Put(7,mAckSequence);
    auto type=packet->Type();
    auto size=packet->size;
    const auto* data=packet->bytes.data();
    int result;
    if (int(mOwner.mProtocol)==3) {
        // The envelope belongs only to the datagram. Reserve its two bytes
        // in addition to the largest possible packet.
        std::array<char,UDPPacket::Capacity+2> framed{};
        if (type!=UDPPacket::Data) framed[1]=char(size);
        std::memcpy(framed.data()+2,data,size);
        result=mOwner.mHost.SendTo(mOwner.mSocket,framed.data(),int(size+2),mAddress,mPort);
    } else {
        result=mOwner.mHost.SendTo(mOwner.mSocket,data,int(size),mAddress,mPort);
    }
    if (result==-1) {
        mOwner.mHost.Log(gpg::STR_Printf("Error sending data to %s",AddressString().c_str()).c_str());
        mDecoder.reset();
        mInput.VirtClose(gpg::Stream::ModeSend);
        mState=5;
        mInputClosed=true;
        return;
    }
    int64_t now=mOwner.Now();
    if (mOwner.mLogging) mOwner.mLog.Write(mOwner,false,now,mAddress,mPort,data,size);
    if (type==UDPPacket::Data) {
        packet->time=Plus(now,RetryDelay(packet->tries));
        ++packet->tries;
        auto it=mUnacked.begin();
        while (it!=mUnacked.end() && (*it)->time<=packet->time) ++it;
        mUnacked.insert(it,std::move(packet));
    } else mOwner.mPool.Recycle(std::move(packet));

    mOwner.mHistory.Record(0,uint64_t(now),int(size));
    ++mNextSequence;
    mAckSequence=0;
    mDeadline=mOutput.Buffered() ? Plus(mOwner.Now(),int64_t(mOwner.mSettings.sendDelay)*1000) : 0;
    mSent[sequence&127]={sequence,mOwner.mHost.Ticks()};
    mBacklog=int(uint32_t(Backlog(now))+size);
    mLastSend=now;
    if (type!=UDPPacket::Ack) mLastActivity=now;
    if (type==UDPPacket::Ping) mPingInterval=2000000;
}

int CNetUDPConnection::SendData() {
    if (mRemove || mState>5) return -1;
    if (mState!=3 && mDisconnected) {
        mRemove=true;
        return -1;
    }
    if (mState==1 || mState==2) {
        if (mAckSequence || Elapsed(mOwner.Now(),mLastSend)>second)
            Transmit(Handshake(mState==2));
        return WaitFor(Plus(mLastSend,second));
    }
    if (mState==3) {
        auto now=mOwner.Now();
        if (Elapsed(now,mLastReceive)>10*second) {
            if (mOwner.mSettings.debug) {
                mOwner.mHost.Log(gpg::STR_Printf("CNetUDPConnection<%d,%s>::SendData(): connection timed out.",
                    int(mOwner.LocalPort()),AddressString().c_str()).c_str());
            }
            mState=4;
        } else {
            PacketPtr p;
            if (!mUnacked.empty() && now>=mUnacked.front()->time) {
                p=std::move(mUnacked.front());
                mUnacked.pop_front();
            } else if (Ready(now)) {
                p=DataPacket();
            } else if (mDisconnected && mSentEnd && mUnacked.empty()) {
                p=Packet(UDPPacket::Disconnect,0,true);                       // 0x4b6420
                mRemove=true;
            } else if (now>=Plus(mLastActivity,mPingInterval)) {
                p=Packet(UDPPacket::Ping,0,true);
            } else if (mAckSequence && now>=mDeadline) {
                p=Packet(UDPPacket::Ack,0,true);
            }
            if (p) Transmit(std::move(p));
            if (mBuffered || mOutput.Buffered()>UDPPacket::MaxData) return 0;
            int wait=WaitFor(Plus(mLastActivity,mPingInterval));
            if (!mUnacked.empty()) wait=std::min(wait,WaitFor(mUnacked.front()->time));
            if (mDeadline && (mAckSequence || mOutput.Buffered() || mDirty))
                wait=std::min(wait,WaitFor(mDeadline));
            return wait;
        }
    }
    if (mState==4) {
        if (mDisconnected) mRemove=true;
        else {
            if (Elapsed(mOwner.Now(),mLastActivity)>mPingInterval)
                Transmit(Packet(UDPPacket::Ping,0,true));
            return WaitFor(Plus(mLastActivity,mPingInterval));
        }
    }
    return -1;
}

unsigned CNetUDPConnector::SendPackets() {
    auto now=Now();
    unsigned delay=~0u;
    // NAT datagrams are sent as-is on both variants of the transport.
    // Failed attempts still contribute to the outgoing history.
    while (!mOutgoing.empty()) {
        auto& d=mOutgoing.front();
        const auto* data=d.packet->bytes.data();
        const auto n=d.packet->size;
        mHost.SendTo(mSocket,data,int(n),d.address,d.port);
        if (mLogging) mLog.Write(*this,false,now,d.address,d.port,data,n);
        mHistory.Record(0,uint64_t(now),int(n));
        mPool.Recycle(std::move(d.packet));
        mOutgoing.pop_front();
    }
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
            // WaitFor truncates to milliseconds. Allow ordinary deadlines
            // within the next millisecond to mature on the following pass.
            // A full window with flushed data cannot advance until a receive.
            const bool blocked=int16_t(c.mDataSequence-c.mRemoteExpected)>32
                && (c.mBuffered || c.mOutput.Buffered()>UDPPacket::MaxData);
            if (before==c.mNextSequence && (!delay || blocked)) {
                if (!wait) delay=0;
                break;
            }
        }
    }
    return delay;
}

} // namespace Moho
