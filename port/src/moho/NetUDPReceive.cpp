#include "NetUDP.h"
#include "gpg/Str.h"
#include "gpg/Time.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
using Filter=gpg::ZLibOutputFilterStream;
constexpr auto sendMode=gpg::Stream::ModeSend;
} // namespace

void CNetUDPConnection::Debug(const char* format,...) const {
    if (!mOwner.mSettings.debug) return;
    va_list args;
    va_start(args,format);
    const auto message=gpg::STR_VPrintf(format,args);
    va_end(args);
    mOwner.mHost.Log(gpg::STR_Printf("CNetUDPConnection<%d,%s>::%s",int(mOwner.LocalPort()),
                                     AddressString().c_str(),message.c_str()).c_str());
}

void CNetUDPConnection::RemoteHeader(const UDPPacket& p) {
    std::memcpy(mPeerNonce.data(),p.bytes.data()+28,32);
    mHandshakeTime=p.Get<int64_t>(19);
    mReceiveCompression=uint8_t(p.bytes[27]);
}

bool CNetUDPConnection::ProcessConnect(const UDPPacket& p) {
    if (p.Get<int64_t>(19)<=mHandshakeTime) {
        Debug("ProcessConnect(): ignoring obsolete CONNECT");
        return true;
    }
    mLastReceive=p.time;
    if (uint8_t(p.bytes[27])>=2) {
        Debug("ProcessConnect(): ignoring connect w/ unknown compression method (%d)",int(uint8_t(p.bytes[27])));
        return true;
    }
    if (mState==3 || mState==4) {
        mState=5;
        mInputClosed=true;
        mInput.VirtClose(sendMode);
        mOwner.Notify();
        return false;
    }
    if (mState<=2) {
        RemoteHeader(p);
        Acknowledge(p.Sequence(),p.time);
        if (mState==1) mState=2;
    }
    return true;
}

void CNetUDPConnection::ProcessAnswer(const UDPPacket& p) {
    // The version check is on CONNECT only. ANSWER echoes the local nonce.
    if (p.size!=92)
        return Debug("ProcessAnswer(): ignoring wrong length ANSWER (got %d bytes, required %d)",int(p.size),92);
    if (p.Get<int64_t>(19)<=mHandshakeTime)
        return Debug("ProcessAnswer(): ignoring obsolete ANSWER");
    if (std::memcmp(mNonce.data(),p.bytes.data()+60,32)!=0)                  // 0x4b3530
        return Debug("ProcessAnswer(): ignoring ANSWER with wrong receiver nonce");
    if (uint8_t(p.bytes[27])>=2)
        return Debug("ProcessConnect(): ignoring answer w/ unknown compression method (%d)",int(uint8_t(p.bytes[27])));
    if (!mState) return Debug("ProcessAnswer(): ignoring ANSWER on pending connection");
    if (mState!=1 && mState!=2)
        return Debug("ProcessAnswer(): ignoring ANSWER on established connection");
    MeasureLatency(p);
    mLastReceive=p.time;
    RemoteHeader(p);
    Establish();
    Acknowledge(p.Sequence(),p.time);
    mOwner.Notify();
}

void CNetUDPConnection::Establish() {
    mState=3;
    CMessage(0x6f).Write(mInput);
    if (mReceiveCompression==1) {
        mOwner.mHost.Log(gpg::STR_Printf("NET: using deflate compression for receives from %s",AddressString().c_str()).c_str());
        mDecoder=std::make_unique<Filter>(mInput,Filter::Inflate);
    } else if (!mReceiveCompression) {
        mOwner.mHost.Log(gpg::STR_Printf("NET: using no compression for receives from %s",AddressString().c_str()).c_str());
    }
}

void CNetUDPConnection::MeasureLatency(const UDPPacket& p) {
    uint16_t ack=p.AckNumber();
    const auto& sent=mSent[ack&127];
    if (!ack || sent.sequence!=ack) return;
    auto elapsed=int64_t(uint64_t(mOwner.mHost.Ticks())-uint64_t(sent.time));
    float sample=float(gpg::time::TicksToMilliseconds(elapsed));
    mLatencies.Push(sample);
    mLatency=mLatencies.Median();
    if (mOwner.mSettings.debug) {
        float jitter=mLatencies.Jitter(mLatency);
        mOwner.mHost.Log(gpg::STR_Printf("Ping time: raw=%7.3fms filtered=%7.3fms, jitter=%7.3f",
                                         double(sample),double(mLatency),double(jitter)).c_str());
    }
    mPingInterval=2000000;
}

bool CNetUDPConnection::ProcessHeader(const UDPPacket& p) {
    switch (mState) {
    case 0: Debug("ProcessAck(): ignoring traffic on Pending connection."); return false;
    case 1: Debug("ProcessAck(): ignoring traffic on Connecting connection."); return false;
    case 5: Debug("ProcessAck(): ignoring traffic on Errored connection."); return false;
    case 2: Establish(); break;
    case 4: mState=3; break;
    }
    if (int16_t(mDataSequence-p.Expected())<0) {
        Debug("ProcessHeader(): ignoring acknowledgement of data we haven't sent (packet=%d, next=%d)",
              int(p.Expected()),int(mDataSequence));
        return false;
    }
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

void CNetUDPConnection::CloseInput() {
    if (mDecoder) {
        if (!mDecoder->VirtClose(sendMode)) {
            mOwner.mHost.Log(gpg::STR_Printf("Error decompressing data from %s: %s",
                                             AddressString().c_str(),"inflate failed").c_str());
            mState=5;
        }
        mDecoder.reset();
    }
    mInput.VirtClose(sendMode);
    mInputClosed=true;
}

void CNetUDPConnection::DrainEarly() {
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
                        mDecoder.reset();
                        DecoderError("inflate failed");
                    }
                } else mInput.WriteBlock(p.Payload(),size);
            }
            ++mExpected;
            delivered=true;
        } else Debug("ProcessAnswer(): ignoring DATA after end-of-stream");
        mOwner.mPool.Recycle(std::move(mEarly.front()));
        mEarly.pop_front();
    }
    mReceiveMask=0;
    for (const auto& p:mEarly)
        mReceiveMask|=1u<<((p->DataNumber()-mExpected-1)&31);
    if (delivered) mOwner.Notify();
}

void CNetUDPConnection::ProcessData(UDPPacket::Ptr& p) {
    if (!ProcessHeader(*p)) return;
    // Even a duplicate or an out-of-window data packet schedules an ACK.
    Acknowledge(p->Sequence(),p->time);
    uint16_t number=p->DataNumber();
    int distance=int16_t(number-mExpected);
    if (distance<0)
        return Debug("ProcessData(): ignoring repeat of old DATA (seqno=%d, expected=%d)",
                     int(number),int(mExpected));
    if (distance>32)
        return Debug("ProcessData(): ignoring DATA from too far in the furture (seqno=%d, expected=%d, delta=%d)",
                     int(number),int(mExpected),distance);
    auto it=mEarly.begin();
    for (;it!=mEarly.end();++it) {
        if (number==(*it)->DataNumber())
            return Debug("ProcessData(): ignoring repeat of future DATA (seqno=%d, expected=%d)",
                         int(number),int(mExpected));
        if (int16_t(number-(*it)->DataNumber())<0) break;
    }
    mLastReceive=p->time;
    mEarly.insert(it,std::move(p));
    DrainEarly();
}

void CNetUDPConnection::ProcessControl(const UDPPacket& p) {
    if (!ProcessHeader(p)) return;
    mLastReceive=p.time;
    if (p.Type()==UDPPacket::Ping) Acknowledge(p.Sequence(),p.time);
    if (p.Type()==UDPPacket::Disconnect && !mInputClosed) {
        mState=5;
        mInputClosed=true;
        CloseInput();
        mOwner.Notify();
    }
}


void CNetUDPConnector::ProcessConnect(uint32_t address,uint16_t port,const UDPPacket& p) {
    if (p.size!=60) {
        if (mSettings.debug) mHost.Log(gpg::STR_Printf(
            "CNetUDPConnector<%d>::ProcessConnect(): ignoring wrong length CONNECT (got %d bytes, required %d) from %s:%d",
            int(LocalPort()),int(p.size),60,NET_FormatAddress(address).c_str(),int(port)).c_str());
        return;
    }
    if (p.Get<uint32_t>(15)!=UDPPacket::Protocol) {
        if (mSettings.debug) mHost.Log(gpg::STR_Printf(
            "CNetUDPConnector<%d>::ProcessConnect(): ignoring connect with wrong protocol (got %d, required %d) from %s:%d",
            int(LocalPort()),p.Get<int32_t>(15),int(UDPPacket::Protocol),NET_FormatAddress(address).c_str(),int(port)).c_str());
        return;
    }
    for (auto& c:mConnections) {
        if (c.Address()==address && c.Port()==port && c.mState<5 && c.ProcessConnect(p)) return;
    }
    if (!mStopping) {
        Add(0,address,port)->ProcessConnect(p);
        Notify();
    }
}

void CNetUDPConnector::ReceivePackets() {
    auto p=mPool.Allocate();
    std::array<char,UDPPacket::Capacity> envelope;
    for (;;) {
        uint32_t address=0;
        uint16_t port=0;
        const bool framed=int(mProtocol)==3;
        int n=mHost.ReceiveFrom(mSocket,framed?envelope.data():p->bytes.data(),
                                int(UDPPacket::Capacity),address,port);
        if (n<0) {
            int error=mHost.LastError();
            if (error!=10035 && mSettings.debug) mHost.Log(gpg::STR_Printf(
                "CNetUDPConnector<%d>::ReceiveData(): recvfrom() failed: %s",
                int(LocalPort()),NET_DescribeError(error)).c_str());
            break;
        }
        // Reject impossible lengths before subtracting the envelope or copying.
        if (n>int(UDPPacket::Capacity) || (framed && n==1)) continue;
        if (framed && n) {
            n-=2;
            std::memcpy(p->bytes.data(),envelope.data()+2,unsigned(n));
        }
        p->size=unsigned(n);
        p->time=Now();
        mHistory.Record(1,uint64_t(p->time),n);
        if (mLogging) mLog.Write(*this,true,p->time,address,port,p->bytes.data(),p->size);
        if (n && p->Type()==8) {
            if (auto provider=mProvider.lock()) {
                mIncoming.push_back({std::move(p),address,port});
                Notify();
                p=mPool.Allocate();
            }
            continue;
        }
        auto reject=[&](const char* format,auto... args) {
            if (!mSettings.debug) return;
            auto reason=gpg::STR_Printf(format,args...);
            mHost.Log(gpg::STR_Printf("CNetUDPConnector<%d>::ReceiveData(): ignoring %s %s:%d",
                       int(LocalPort()),reason.c_str(),NET_FormatAddress(address).c_str(),int(port)).c_str());
        };
        if (p->size<UDPPacket::Header) {
            reject("short (%d bytes) packet from",n);
            continue;
        }
        auto type=p->Type();
        if (type>=9) {
            reject("unknown packet type (%d) from",int(type));
            continue;
        }
        if (p->size!=p->Length()+UDPPacket::Header) {
            reject("packet with payload length mismatch (got %d, header says %d) from",
                   n,int(p->Length()+UDPPacket::Header));
            continue;
        }
        if (type==UDPPacket::Connect) {
            ProcessConnect(address,port,*p);
            continue;
        }
        auto it=std::find_if(mConnections.begin(),mConnections.end(),[&](const auto& c) {
            return c.Address()==address && c.Port()==port && c.mState<5;
        });
        if (it==mConnections.end()) {
            reject("packet of type %d from unknown host",int(type));
            continue;
        }
        switch (type) {
        case UDPPacket::Answer: it->ProcessAnswer(*p); break;
        case UDPPacket::Data: it->ProcessData(p); break;
        case UDPPacket::Ack: case UDPPacket::Ping: case UDPPacket::Disconnect:
            it->ProcessControl(*p);
            break;
        default: reject("unimplemented packet of type %d from",int(type)); break;
        }
        if (!p) p=mPool.Allocate();
    }
    mPool.Recycle(std::move(p));
}

} // namespace Moho
