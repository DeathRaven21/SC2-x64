#include "NetTCP.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
namespace {
void LogError(NetTCPHost& host,const char* operation) {
    host.Log(gpg::STR_Printf("%s: %s",operation,host.Error()).c_str());
}

uint16_t Port(NetTCPHost& host,NetSocket socket) {
    uint32_t address=0;
    uint16_t port=0;
    host.SocketName(socket,address,port);
    return port;
}
} // namespace

CNetTCPBuf::CNetTCPBuf(NetTCPHost& host,NetSocket socket) : mHost(host),mSocket(socket) {
    mReadStart=mReadPos=mReadEnd=mInput.data();
    mWriteStart=mWritePos=mOutput.data();
    mWriteEnd=mWriteStart+Capacity;
}
CNetTCPBuf::~CNetTCPBuf() { VirtClose(Mode(mMode)); }

uint16_t CNetTCPBuf::LocalPort() const { return Port(mHost,mSocket); }
uint32_t CNetTCPBuf::PeerAddress() const {
    uint32_t address=0;
    uint16_t port=0;
    mHost.PeerName(mSocket,address,port);
    return address;
}
uint16_t CNetTCPBuf::PeerPort() const {
    uint32_t address=0;
    uint16_t port=0;
    mHost.PeerName(mSocket,address,port);
    return port;
}

unsigned CNetTCPBuf::VirtRead(char* data,unsigned n) { return Read(data,n,true); }
unsigned CNetTCPBuf::VirtReadNonBlocking(char* data,unsigned n) { return Read(data,n,false); }

bool CNetTCPBuf::Ready() const {
    int selected=mHost.SelectRead(mSocket);
    return selected==-1 || selected>0;
}

unsigned CNetTCPBuf::Read(char* data,unsigned n,bool blocking) {
    if (mSocket==InvalidSocket || mEnded || !n || !data) return 0;
    unsigned copied=0;
    for (;;) {
        auto buffered=mReadPos==mReadEnd ? 0u : unsigned(mReadEnd-mReadPos);
        if (n<=buffered) {
            std::memcpy(data,mReadPos,n);
            mReadPos+=n;
            return copied+n;
        }
        if (buffered) {
            std::memcpy(data,mReadPos,buffered);
            data+=buffered;
            copied+=buffered;
            n-=buffered;
        }
        mReadPos=mReadEnd=mInput.data();
        if (!blocking && !Ready()) return copied;
        bool direct=n>=Capacity;
        int received=mHost.Receive(mSocket,direct ? data : mInput.data(),int(direct ? n : Capacity));
        if (received<=0) {
            if (received<0) LogError(mHost,"CNetTCPBuf::Read(): recv() failed");
            mEnded=true;
            return copied;
        }
        if (direct) {
            // The retail function only counts bytes copied out of its
            // internal buffer, even when recv fills the destination.
            data+=received;
            n-=unsigned(received);
            if (!n) return copied;
        } else mReadEnd+=received;
    }
}

bool CNetTCPBuf::VirtWrite(const char* data,unsigned n) {
    if (mSocket==InvalidSocket || !(mMode&ModeSend)) return false;
    if (!n) return true;
    if (!data) return false;
    auto space=unsigned(mWriteEnd-mWritePos);
    if (n<=space) {
        std::memcpy(mWritePos,data,n);
        mWritePos+=n;
        return true;
    }
    if (space) {
        std::memcpy(mWritePos,data,space);
        mWritePos+=space;
        data+=space;
        n-=space;
    }
    VirtFlush();
    if (n<Capacity) {
        std::memcpy(mOutput.data(),data,n);
        mWritePos=mOutput.data()+n;
    } else if (mHost.Send(mSocket,data,int(n))==-1) {
        LogError(mHost,"CNetTCPBuf::Write(): send() failed");
    }
    // Crossing the buffer boundary always returns false in this build.
    return false;
}

bool CNetTCPBuf::VirtFlush() {
    if (mSocket==InvalidSocket) return false;
    if (mWritePos!=mWriteStart) {
        if (mHost.Send(mSocket,mOutput.data(),int(mWritePos-mWriteStart))==-1)
            LogError(mHost,"CNetTCPBuf::Flush(): send() failed");
        mWritePos=mOutput.data();
    }
    return true;
}

bool CNetTCPBuf::VirtClose(Mode mode) {
    if (mSocket==InvalidSocket) return true;
    if (mode&mMode&ModeSend) {
        VirtFlush();
        mHost.Shutdown(mSocket,1);
        mMode&=~ModeSend;
        mWriteStart=mWritePos=mWriteEnd=nullptr;
    }
    if (mode&mMode&ModeReceive) {
        mHost.Shutdown(mSocket,0);
        mMode&=~ModeReceive;
        mReadStart=mReadPos=mReadEnd=nullptr;
    }
    if (!mMode) {
        mHost.Close(mSocket);
        mSocket=InvalidSocket;
    }
    return true;
}

std::unique_ptr<INetTCPSocket> NET_TCPConnect(NetTCPHost& host,uint32_t address,uint16_t port) {
    if (!host.Init()) return {};
    auto socket=host.Socket(2,1,6);
    if (socket==InvalidSocket || host.Connect(socket,address,port)==-1) {
        auto peer=NET_FormatAddress(address);
        host.Log(gpg::STR_Printf("NET_TCPConnect(%s:%d): %s() failed: %s",
                                 peer.c_str(),int(port),socket==InvalidSocket ? "socket" : "connect",
                                 host.Error()).c_str());
        if (socket!=InvalidSocket) host.Close(socket);
        return {};
    }
    try { return std::make_unique<CNetTCPBuf>(host,socket); }
    catch (...) { host.Close(socket); throw; }
}

uint16_t CNetTCPServerImpl::LocalPort() const { return Port(mHost,mSocket); }

std::unique_ptr<INetTCPSocket> CNetTCPServerImpl::Accept() {
    uint32_t address=0;
    uint16_t port=0;
    auto socket=mHost.Accept(mSocket,address,port);
    if (socket==InvalidSocket) {
        LogError(mHost,"CNetTCPServerImpl::Accept(): accept() failed");
        return {};
    }
    try { return std::make_unique<CNetTCPBuf>(mHost,socket); }
    catch (...) { mHost.Close(socket); throw; }
}

void CNetTCPServerImpl::Close() {
    if (mSocket==InvalidSocket) return;
    mHost.Close(mSocket);
    mSocket=InvalidSocket;
}

std::unique_ptr<INetTCPServer> NET_CreateTCPServer(NetTCPHost& host,uint16_t port,uint32_t address) {
    if (!host.Init()) return {};
    auto socket=host.Socket(2,1,6);
    auto fail=[&](const char* operation) {
        host.Log(gpg::STR_Printf("NET_CreateTCPServer(%d): %s() failed: %s",
                                 int(port),operation,host.Error()).c_str());
        if (socket!=InvalidSocket) host.Close(socket);
    };
    if (socket==InvalidSocket) { fail("socket"); return {}; }
    if (host.Bind(socket,address,port)==-1) { fail("bind"); return {}; }
    if (host.Listen(socket,5)==-1) { fail("listen"); return {}; }
    try { return std::make_unique<CNetTCPServerImpl>(host,socket); }
    catch (...) { host.Close(socket); throw; }
}

} // namespace Moho
