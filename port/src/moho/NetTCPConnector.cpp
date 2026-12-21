#include "NetTCPConnector.h"
#include "Task.h"
#include "gpg/Str.h"
#include "gpg/Time.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
constexpr int WouldBlock=10035;
constexpr uint8_t ConnectFailed=0x6e,Connected=0x6f,Lost=0x70,EndOfStream=0x71;

// The weak reference on the stack is independent of the public Self().
// Message receivers may release the connector before returning to the poll.
class Watch final : private WeakLink {
public:
    explicit Watch(WeakLink*& head) { Set(&head); }
    Watch(const Watch&)=delete;
    ~Watch() { UnlinkFromChain(); }                                            // 0x4b3350
    bool Alive() const { return mOwner!=nullptr; }                             // 0x4b3370
};

std::string Endpoint(uint32_t address,uint16_t port) {
    return gpg::STR_Printf("%s:%d",NET_FormatAddress(address).c_str(),int(port));
}
} // namespace

CNetTCPConnection::CNetTCPConnection(CNetTCPConnector& owner,NetSocket socket,
        uint32_t address,uint16_t port,State state)
    : mOwner(owner),mSocket(socket),mAddress(address),mPort(port),mState(state),
      mLastReceive(owner.mHost.Ticks()) {
    if (mOwner.mWakeEvent) mOwner.mHost.EventSelect(socket,mOwner.mWakeEvent,0x31);
    MoveToTailOf(&owner.mConnections);
}

CNetTCPConnection::~CNetTCPConnection() {
    if (mSocket!=InvalidSocket) mOwner.mHost.Close(mSocket);
    Unlink();
}

void CNetTCPConnection::Push() {
    if (mDisconnect) { delete this; return; }
    if (mSendClosed || mSendError || (mState!=State::Connected && mState!=State::ReadClosed))
        return;
    auto& host=mOwner.mHost;
    for (;;) {
        if (mUnsent<mBuffer.size()) {
            unsigned count=std::min(mOutput.Buffered(),unsigned(mBuffer.size())-mUnsent);
            if (count) mUnsent+=mOutput.ReadBlock(mBuffer.data()+mUnsent,count);
        }
        if (!mUnsent) {
            if (mOutput.AtEnd()) {
                host.Shutdown(mSocket,1);
                mSendClosed=true;
            }
            return;
        }
        int sent=host.Send(mSocket,mBuffer.data(),int(mUnsent));
        if (sent<0) {
            if (host.LastError()!=WouldBlock) {
                host.Log(gpg::STR_Printf("CNetTCPConnection::Push: send() failed: %s",
                                         host.Error()).c_str());
                mSendError=true;
                if (mOwner.mWakeEvent) host.Signal(mOwner.mWakeEvent);
            }
            return;
        }
        // Retain unsent bytes for a later call if the host made no progress.
        if (!sent) return;
        if (unsigned(sent)>mUnsent) throw std::runtime_error("invalid TCP send count");
        mUnsent-=unsigned(sent);
        if (mUnsent) std::memmove(mBuffer.data(),mBuffer.data()+sent,mUnsent);
    }
}

void CNetTCPConnection::Pull() {
    Watch owner(mOwner.mWeakHead);
    if (mDisconnect) { delete this; return; }
    auto& host=mOwner.mHost;
    auto log=[&](const char* reason) {
        host.Log(gpg::STR_Printf("CNetTCPConnection<%s>::Pull(): %s",
                                 AddressString().c_str(),reason).c_str());
    };
    auto notify=[&](uint8_t type) {
        CMessage event(type);
        Dispatch(event);
        if (owner.Alive() && mDisconnect) delete this;
    };

    if (mState==State::Connecting) {
        bool writable=false,except=false;
        if (!host.SelectConnect(mSocket,writable,except)) return;
        if (writable) {
            log("connection succeeded");
            mState=State::Connected;
            CMessage(Connected).Write(mInput);
        } else if (except) {
            log("connection failed");
            mState=State::Failed;
            notify(ConnectFailed);
            return;
        }

        // The peer identifies its listener using the first message's two
        // payload bytes, independent of the ephemeral TCP source port.
        CMessage hello(0);
        CMessageStream stream(hello);
        uint16_t local=mOwner.LocalPort();
        stream.WriteBlock(reinterpret_cast<const char*>(&local),sizeof local);
        hello.Write(mOutput);
    } else if (mState!=State::Connected) {
        if (mState==State::ReadClosed && mSendError) {
            mState=State::Failed;
            CMessage event(Lost);
            Dispatch(event);
        }
        return;
    }

    bool readError=false;
    while (!mReadClosed) {
        char bytes[2048];
        int count=host.Receive(mSocket,bytes,sizeof bytes);
        if (count<0) {
            if (host.LastError()==WouldBlock) break;
            log(gpg::STR_Printf("recv() failed: %s",host.Error()).c_str());
            readError=true;
        } else {
            mLastReceive=host.Ticks();
            if (count>0) {
                if (unsigned(count)>sizeof bytes) throw std::runtime_error("invalid TCP receive count");
                mInput.WriteBlock(bytes,unsigned(count));
                continue;
            }
            log("at end of stream.");
        }
        mInput.VirtClose(gpg::Stream::ModeSend);
        mReadClosed=true;
    }

    while (mReader.ReadNonBlocking(mInput)) {
        if (!Dispatch(mReader)) {
            host.Log(gpg::STR_Printf("No receiver for message type %d received from %s.",
                                     int(mReader.Type()),AddressString().c_str()).c_str());
        }
        if (!owner.Alive()) return;
        if (mDisconnect) { delete this; return; }
        mReader.Clear();
    }
    if (readError || mSendError) {
        mState=State::Failed;
        notify(Lost);
    } else if (mInput.AtEnd()) {
        mState=State::ReadClosed;
        notify(EndOfStream);
    }
}

float CNetTCPConnection::LastReceiveAge() const {
    auto elapsed=uint64_t(mOwner.mHost.Ticks())-uint64_t(mLastReceive);
    return float(gpg::time::TicksToMilliseconds(int64_t(elapsed)));
}

void CNetTCPConnection::Send(const CMessage& message) { message.Write(mOutput); }
void CNetTCPConnection::CloseSend() { mOutput.VirtClose(gpg::Stream::ModeSend); }
std::string CNetTCPConnection::AddressString() const { return Endpoint(mAddress,mPort); }

struct CNetTCPConnector::SPartialConnection final : gpg::DListNode {
    CNetTCPConnector& owner;
    NetSocket socket;
    uint32_t address;
    uint16_t port;
    gpg::PipeStream input;
    CMessageReader reader;

    SPartialConnection(CNetTCPConnector& c,NetSocket s,uint32_t a,uint16_t p) // 0x4b21e0
        : owner(c),socket(s),address(a),port(p) {
        MoveToTailOf(&owner.mPartial);
    }
    ~SPartialConnection() {                                                   // 0x4b2260
        if (socket!=InvalidSocket) owner.mHost.Close(socket);
        Unlink();
    }

    bool CompleteHello() {
        if (!reader.ReadNonBlocking(input)) return false;
        CMessageStream hello(reader);
        uint16_t listener=0;
        // Do not use an uninitialized port after a short read.
        if (hello.ReadBlock(reinterpret_cast<char*>(&listener),sizeof listener)==sizeof listener)
            owner.Promote(*this,listener);
        return true;
    }

    // Return true only while waiting for more data.
    bool Pull() {                                                              // 0x4b22b0
        auto& host=owner.mHost;
        for (;;) {
            char bytes[2048];
            int count=host.Receive(socket,bytes,sizeof bytes);
            if (count<=0) {
                if (count<0 && host.LastError()==WouldBlock) return true;
                std::string reason=count<0 ? gpg::STR_Printf("recv() failed: %s",host.Error())
                                           : "at end of stream.";
                host.Log(gpg::STR_Printf("SPartialConnection<%s>::Pull(): %s",
                                         Endpoint(address,port).c_str(),reason.c_str()).c_str());
                return false;
            }
            if (unsigned(count)>sizeof bytes) throw std::runtime_error("invalid TCP receive count");
            input.WriteBlock(bytes,unsigned(count));
            if (CompleteHello()) return false;
        }
    }
};

std::unique_ptr<CNetTCPConnector> NET_MakeTCPConnector(NetTCPConnectorHost& host,uint16_t port) {
    if (!host.Init()) return {};
    auto socket=host.Socket(2,1,6);
    if (socket==InvalidSocket) {
        host.Log(gpg::STR_Printf("NET_MakeConnector: socket() failed: %s",host.Error()).c_str());
        return {};
    }
    try {
        if (host.Nonblocking(socket,true)==-1) {
            host.Log(gpg::STR_Printf("NET_MakeConnector: ioctlsocket(FIONBIO) failed: %s",
                                     host.Error()).c_str());
        } else if (host.Bind(socket,0,port)==-1) {
            host.Log(gpg::STR_Printf("NET_MakeConnector: bind(%d) failed: %s",
                                     int(port),host.Error()).c_str());
        } else if (host.Listen(socket,5)==-1) {
            host.Log(gpg::STR_Printf("NET_MakeConnector: listen() failed: %s",host.Error()).c_str());
        } else return std::make_unique<CNetTCPConnector>(host,socket);
    } catch (...) { host.Close(socket); throw; }
    host.Close(socket);
    return {};
}

CNetTCPConnector::CNetTCPConnector(NetTCPConnectorHost& host,NetSocket socket,void* wakeEvent)
    : mHost(host),mListener(socket),mWakeEvent(wakeEvent) {}

CNetTCPConnector::~CNetTCPConnector() {
    while (!mConnections.Empty()) delete static_cast<CNetTCPConnection*>(mConnections.mNext);
    // The x86 destructor unlinks the partial list without reclaiming its
    // nodes. Own unfinished handshakes and their accepted sockets too.
    while (!mPartial.Empty()) delete static_cast<SPartialConnection*>(mPartial.mNext);
    if (mListener!=InvalidSocket) mHost.Close(mListener);
    WEAK_InvalidateAll(mWeakHead);
}

uint16_t CNetTCPConnector::LocalPort() const {
    uint32_t address=0;
    uint16_t port=0;
    mHost.SocketName(mListener,address,port);
    return port;
}

CNetTCPConnection* CNetTCPConnector::Connect(uint32_t address,uint16_t port) {
    auto socket=mHost.Socket(2,1,6);
    auto logError=[&](const char* operation) {
        mHost.Log(gpg::STR_Printf("CNetTCPConnector::Connect(%s): %s failed: %s",
            Endpoint(address,port).c_str(),operation,mHost.Error()).c_str());
    };
    if (socket==InvalidSocket) { logError("socket()"); return nullptr; }
    try {
        if (mHost.Nonblocking(socket,true)==-1) logError("ioctlsocket(FIONBIO)");
        else if (mHost.Connect(socket,address,port)==-1 && mHost.LastError()!=WouldBlock)
            logError("connect()");
        else {
            mHost.Log(gpg::STR_Printf("CNetTCPConnector::Connect(%s)...",
                                       Endpoint(address,port).c_str()).c_str());
            return new CNetTCPConnection(*this,socket,address,port,State::Connecting);
        }
    } catch (...) { mHost.Close(socket); throw; }
    mHost.Close(socket);
    return nullptr;
}

bool CNetTCPConnector::Pending(uint32_t& address,uint16_t& port) {
    for (auto p=mConnections.mNext;p!=&mConnections;p=p->mNext) {
        auto connection=static_cast<CNetTCPConnection*>(p);
        if (connection->mState==State::Pending) {
            address=connection->Address();
            port=connection->Port();
            return true;
        }
    }
    return false;
}

CNetTCPConnection* CNetTCPConnector::Find(uint32_t address,uint16_t port,State state) {
    for (auto p=mConnections.mNext;p!=&mConnections;p=p->mNext) {
        auto c=static_cast<CNetTCPConnection*>(p);
        if (c->Address()==address && c->Port()==port && c->mState==state) return c;
    }
    return nullptr;
}

CNetTCPConnection* CNetTCPConnector::Accept(uint32_t address,uint16_t port) {
    mHost.Log(gpg::STR_Printf("CNetTCPConnector::Accept(%s)",Endpoint(address,port).c_str()).c_str());
    if (auto pending=Find(address,port,State::Pending)) {
        pending->mState=State::Connected;
        return pending;
    }
    return new CNetTCPConnection(*this,InvalidSocket,address,port,State::Waiting);
}

void CNetTCPConnector::Reject(uint32_t address,uint16_t port) {
    mHost.Log(gpg::STR_Printf("CNetTCPConnector::Reject(%s)",Endpoint(address,port).c_str()).c_str());
    if (auto pending=Find(address,port,State::Pending)) pending->Disconnect();
}

void CNetTCPConnector::Poll() {
    uint32_t address=0;
    uint16_t port=0;
    auto socket=mHost.Accept(mListener,address,port);
    if (socket==InvalidSocket) {
        if (mHost.LastError()!=WouldBlock)
            mHost.Log(gpg::STR_Printf("CNetTCPConnector::Pull: accept() failed: %s",
                                      mHost.Error()).c_str());
    } else {
        try {
            mHost.Log(gpg::STR_Printf("CNetTCPConnector::Pull(): accepted connection from %s",
                                      Endpoint(address,port).c_str()).c_str());
            new SPartialConnection(*this,socket,address,port);
        } catch (...) { mHost.Close(socket); throw; }
    }

    Watch owner(mWeakHead);
    for (auto p=mPartial.mNext;p!=&mPartial;) {
        auto partial=static_cast<SPartialConnection*>(p);
        p=p->mNext;
        if (!partial->Pull()) delete partial;
    }
    for (auto p=mConnections.mNext;p!=&mConnections;) {
        auto c=static_cast<CNetTCPConnection*>(p);
        p=p->mNext;
        c->Pull();
        if (!owner.Alive()) return;
    }
}

void CNetTCPConnector::Promote(SPartialConnection& partial,uint16_t port) {
    auto c=Find(partial.address,port,State::Waiting);
    if (c) {
        c->mSocket=partial.socket;
        c->mState=State::Connected;
    } else {
        c=new CNetTCPConnection(*this,partial.socket,partial.address,port,State::Pending);
    }
    partial.socket=InvalidSocket;
    CMessage(Connected).Write(c->mInput);
    partial.input.VirtClose(gpg::Stream::ModeSend);
    while (!partial.input.AtEnd()) {
        char bytes[2048];
        unsigned count=partial.input.ReadBlock(bytes,sizeof bytes);
        c->mInput.WriteBlock(bytes,count);
    }
}

void CNetTCPConnector::FlushPending() {
    // Advance the writer boundaries only. Poll still reads and dispatches
    // the framed messages. Dispatch still handles partial sends.
    for (auto p=mPartial.mNext;p!=&mPartial;) {
        auto* partial=static_cast<SPartialConnection*>(p);
        p=p->mNext;
        partial->input.VirtFlush();
        if (partial->CompleteHello()) delete partial;
    }
    for (auto p=mConnections.mNext;p!=&mConnections;p=p->mNext) {
        auto* c=static_cast<CNetTCPConnection*>(p);
        c->mInput.VirtFlush();
        c->mOutput.VirtFlush();
    }
}

void CNetTCPConnector::Dispatch() {
    for (auto p=mConnections.mNext;p!=&mConnections;) {
        auto c=static_cast<CNetTCPConnection*>(p);
        p=p->mNext;
        c->Push();
    }
}

void CNetTCPConnector::SetEvent(void* event) {
    // 0x4b3180 selects existing sockets only. It leaves +0x1c unchanged.
    mHost.EventSelect(mListener,event,8);
    for (auto p=mConnections.mNext;p!=&mConnections;p=p->mNext)
        mHost.EventSelect(static_cast<CNetTCPConnection*>(p)->mSocket,event,0x31);
}

} // namespace Moho
