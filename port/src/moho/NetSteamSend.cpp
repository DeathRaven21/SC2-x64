#include "NetSteam.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
using PacketPtr=SteamPacket::Ptr;
constexpr int64_t second=1000000;
int64_t Plus(int64_t a,int64_t b) { return int64_t(uint64_t(a)+uint64_t(b)); }
int64_t Elapsed(int64_t a,int64_t b) { return int64_t(uint64_t(a)-uint64_t(b)); }
} // namespace

int CNetSteamConnection::Backlog(int64_t now) {
    return NetBacklog(mBacklog,Elapsed(now,mLastSend),mOwner.mSettings.maxSendRate);
}
bool CNetSteamConnection::Ready(int64_t now) {
    if (int16_t(mDataSequence-mRemoteExpected)>32) return false;
    if (mOutput.AtEnd() && !mSentEnd) return true;
    if (now<=mDeadline && !mBuffered && now<Plus(mLastActivity,mPingInterval))
        return mOutput.Buffered()>=SteamPacket::MaxData;
    if (mDirty) {
        if (mEncoder) mEncoder->VirtFlush();
        mOutput.VirtFlush();
        mDirty=false;
    }
    return mOutput.Buffered()!=0;
}

PacketPtr CNetSteamConnection::Packet(uint8_t type,unsigned size,bool window) {
    if (size>SteamPacket::Capacity-SteamPacket::Header) throw std::length_error("Steam packet payload");
    auto packet=mOwner.mPool.Allocate();
    packet->tries=0;
    packet->size=SteamPacket::Header+size;
    packet->bytes[0]=char(type);
    packet->Put<uint32_t>(1,window ? mReceiveMask : 0);
    packet->Put<uint16_t>(9,window ? mDataSequence : 0);
    packet->Put<uint16_t>(11,window ? mExpected : 0);
    packet->Put<uint16_t>(13,uint16_t(size));
    return packet;
}
PacketPtr CNetSteamConnection::Handshake(bool answer) {
    auto p=Packet(answer ? SteamPacket::Answer : SteamPacket::Connect,answer ? 77 : 45,false);
    p->Put<uint32_t>(15,SteamPacket::Protocol);
    p->Put<int64_t>(19,mOwner.Now());
    p->bytes[27]=char(mSendCompression);
    std::memcpy(p->bytes.data()+28,mNonce.data(),32);
    if (answer) std::memcpy(p->bytes.data()+60,mPeerNonce.data(),32);
    return p;
}
PacketPtr CNetSteamConnection::DataPacket() {
    unsigned n=std::min(mOutput.Buffered(),SteamPacket::MaxData);
    auto p=Packet(SteamPacket::Data,n,true);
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

void CNetSteamConnection::Transmit(PacketPtr packet) {
    uint16_t sequence=mNextSequence;
    packet->Put(5,sequence);
    packet->Put(7,mAckSequence);
    auto type=packet->Type();
    auto size=packet->size;
    if (!mOwner.mHost.Submit(mId,packet->bytes.data(),size)) {
        gpg::LOG_Printf("Error sending data to %s",AddressString().c_str());
        mDecoder.reset();
        mInput.VirtClose(gpg::Stream::ModeSend);
        mState=5;
        mInputClosed=true;
        return;
    }
    int64_t now=mOwner.Now();
    if (mOwner.mLogging)
        mOwner.mPacketLog.Write(mOwner,false,now,uint32_t(mId),0,packet->bytes.data(),size);
    if (type==SteamPacket::Data) {
        packet->time=Plus(now,RetryDelay(packet->tries));
        ++packet->tries;
        auto it=mUnacked.begin();
        while (it!=mUnacked.end() && (*it)->time<=packet->time) ++it;
        mUnacked.insert(it,std::move(packet));
    } else mOwner.mPool.Recycle(std::move(packet));

    mOwner.Record(0,uint64_t(now),int(size));
    ++mNextSequence;
    mAckSequence=0;
    mDeadline=mOutput.Buffered() ? Plus(mOwner.Now(),int64_t(mOwner.mSettings.sendDelay)*1000) : 0;
    mSent[sequence&127]={sequence,mOwner.mHost.Ticks()};
    mBacklog=int(uint32_t(Backlog(now))+size);
    mLastSend=now;
    if (type!=SteamPacket::Ack) mLastActivity=now;
    if (type==SteamPacket::Ping) mPingInterval=2000000;
}

int CNetSteamConnection::SendData() {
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
        if (Elapsed(now,mLastReceive)>10*second) mState=4;
        else {
            PacketPtr p;
            if (!mUnacked.empty() && now>=mUnacked.front()->time) {
                p=std::move(mUnacked.front());
                mUnacked.pop_front();
            } else if (Ready(now)) {
                p=DataPacket();
            } else if (mDisconnected && mSentEnd) {
                p=Packet(SteamPacket::Disconnect,0,true);                       // 0x4ac400
                mRemove=true;
            } else if (now>=Plus(mLastActivity,mPingInterval)) {
                p=Packet(SteamPacket::Ping,0,true);
            } else if (mAckSequence && now>=mDeadline) {
                p=Packet(SteamPacket::Ack,0,true);
            }
            if (p) Transmit(std::move(p));
            if (mBuffered || mOutput.Buffered()>SteamPacket::MaxData) return 0;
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
                Transmit(Packet(SteamPacket::Ping,0,true));
            return WaitFor(Plus(mLastActivity,mPingInterval));
        }
    }
    return -1;
}

} // namespace Moho
