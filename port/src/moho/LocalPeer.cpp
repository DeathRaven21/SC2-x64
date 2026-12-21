#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include "LocalPeer.h"
#include "NetTCPConnector.h"
#include <algorithm>
#include <chrono>
#include <utility>

namespace Moho {
namespace {
using Clock=std::chrono::steady_clock;
constexpr uint32_t localAddress=0x7f000001u;

// The game connector handles the greeting, framing, partial reads and writes.
// A listener asks Windows for exactly one exclusive loopback endpoint. The
// connecting player needs no listener or second explicit bind.
class Loopback final : public NetTCPConnectorHost {
    NetSocket listener=InvalidSocket,peer=InvalidSocket;
    bool started=false;
    int error=0;

    int Fail(int reason) { error=reason; return SOCKET_ERROR; }
    int Result(int rc) { return rc==SOCKET_ERROR ? Fail(WSAGetLastError()) : rc; }
    static void CloseSocket(NetSocket& s) {
        if (s!=InvalidSocket) closesocket(std::exchange(s,InvalidSocket));
    }
    int Endpoint(NetSocket s,uint32_t& addr,uint16_t& port,bool remote) {
        sockaddr_in ip{};
        int length=sizeof ip;
        auto* raw=reinterpret_cast<sockaddr*>(&ip);
        if (s==InvalidSocket && !remote) s=peer;
        int rc=remote ? getpeername(s,raw,&length) : getsockname(s,raw,&length);
        if (rc==SOCKET_ERROR) return Result(rc);
        if (ip.sin_family!=AF_INET || ntohl(ip.sin_addr.s_addr)!=localAddress)
            return Fail(WSAEADDRNOTAVAIL);
        addr=localAddress;
        port=ntohs(ip.sin_port);
        return 0;
    }
    bool Configure(NetSocket s) {
        BOOL on=TRUE;
        return Nonblocking(s,true)==0 && Result(setsockopt(s,IPPROTO_TCP,TCP_NODELAY,
                          reinterpret_cast<const char*>(&on),sizeof on))==0;
    }

public:
    bool hosting=false;
    unsigned target=0;
    void Stop() {
        CloseSocket(peer);
        CloseSocket(listener);
    }
    ~Loopback() override {
        Stop();
        if (started) WSACleanup();
    }
    int Startup(uint16_t version) override {
        WSADATA data{};
        error=WSAStartup(version,&data);
        started=error==0;
        return error;
    }
    int LastError() override { return error; }
    void Log(const char*) override {}
    NetSocket Socket(int family,int type,int protocol) override {
        if (family!=AF_INET || type!=SOCK_STREAM || protocol!=IPPROTO_TCP ||
            listener!=InvalidSocket || peer!=InvalidSocket) {
            Fail(WSAEINVAL);
            return InvalidSocket;
        }
        auto s=WSASocketW(AF_INET,SOCK_STREAM,IPPROTO_TCP,nullptr,0,WSA_FLAG_NO_HANDLE_INHERIT);
        if (s==INVALID_SOCKET) { Fail(WSAGetLastError()); return InvalidSocket; }
        if (hosting) listener=s;
        else peer=s;
        return s;
    }
    int Bind(NetSocket s,uint32_t address,uint16_t port) override {
        if (!hosting || listener!=s || address!=0 || port!=0) return Fail(WSAEINVAL);
        BOOL on=TRUE;
        if (Result(setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,
                            reinterpret_cast<const char*>(&on),sizeof on))) return SOCKET_ERROR;
        sockaddr_in ip{};
        ip.sin_family=AF_INET;
        ip.sin_addr.s_addr=htonl(localAddress);
        return Result(bind(s,reinterpret_cast<const sockaddr*>(&ip),sizeof ip));
    }
    int Nonblocking(NetSocket s,bool value) override {
        u_long active=value?1u:0u;
        return Result(ioctlsocket(s,FIONBIO,&active));
    }
    int Close(NetSocket s) override {
        if (s==listener) CloseSocket(listener);
        if (s==peer) CloseSocket(peer);
        return 0;
    }
    int EventSelect(NetSocket s,void* event,int flags) override {
        return s==InvalidSocket ? 0 : Result(WSAEventSelect(s,event,flags));
    }
    int SocketName(NetSocket s,uint32_t& a,uint16_t& p) override { return Endpoint(s,a,p,false); }
    int PeerName(NetSocket s,uint32_t& a,uint16_t& p) override { return Endpoint(s,a,p,true); }
    int Listen(NetSocket s,int) override {
        return hosting && s==listener ? Result(listen(s,1)) : Fail(WSAEINVAL);
    }
    NetSocket Accept(NetSocket s,uint32_t& a,uint16_t& p) override {
        if (s==InvalidSocket || s!=listener || peer!=InvalidSocket) {
            Fail(WSAEWOULDBLOCK);
            return InvalidSocket;
        }
        auto accepted=accept(s,nullptr,nullptr);
        if (accepted==INVALID_SOCKET) { Fail(WSAGetLastError()); return InvalidSocket; }
        if (PeerName(accepted,a,p)!=0 || !Configure(accepted)) {
            closesocket(accepted);
            return InvalidSocket;
        }
        peer=accepted;
        CloseSocket(listener);
        return peer;
    }
    int Connect(NetSocket s,uint32_t a,uint16_t p) override {
        if (hosting || s!=peer || a!=localAddress || !p || p!=target) return Fail(WSAEINVAL);
        if (!Configure(s)) return SOCKET_ERROR;
        sockaddr_in ip{};
        ip.sin_family=AF_INET;
        ip.sin_port=htons(p);
        ip.sin_addr.s_addr=htonl(localAddress);
        return Result(connect(s,reinterpret_cast<const sockaddr*>(&ip),sizeof ip));
    }
    int SelectConnect(NetSocket s,bool& writable,bool& except) override {
        fd_set out,bad;
        FD_ZERO(&out);
        FD_ZERO(&bad);
        FD_SET(s,&out);
        FD_SET(s,&bad);
        timeval now{};
        int rc=Result(select(0,nullptr,&out,&bad,&now));
        except=rc==SOCKET_ERROR || FD_ISSET(s,&bad);
        writable=!except && FD_ISSET(s,&out);
        return rc;
    }
    int SelectRead(NetSocket s) override {
        fd_set input;
        FD_ZERO(&input);
        FD_SET(s,&input);
        timeval now{};
        return Result(select(0,&input,nullptr,nullptr,&now));
    }
    int Receive(NetSocket s,char* data,int n) override { return Result(recv(s,data,n,0)); }
    int Send(NetSocket s,const char* data,int n) override { return Result(send(s,data,n,0)); }
    int Shutdown(NetSocket s,int how) override { return Result(shutdown(s,how)); }
    void Signal(void* event) override { SetEvent(event); }
    int64_t Ticks() override { return gpg::time::GetTicks(); }
};
} // namespace

struct LocalPeer::Impl final : IClientEvents {
    Loopback host;
    std::unique_ptr<CNetTCPConnector> owner;
    std::shared_ptr<CNetTCPConnector> transport;
    IClientManager* clients=nullptr;
    CNetClient* other=nullptr;
    Status state=Status::Idle;
    std::string error;
    unsigned port=0,pendingBeat=0;
    bool requestedClose=false;
    const std::chrono::milliseconds timeout;
    Clock::time_point deadline;
    std::function<bool()> cancel;
    Payload payload;
    gpg::MemBuffer<const char> pendingPayload;

    struct ClientOwner;
    explicit Impl(unsigned timeoutMs):timeout(std::max(1u,timeoutMs)) {}
    void Arm() { deadline=Clock::now()+timeout; }
    bool Fail(Status reason,const char* why) {
        state=reason;
        error=why;
        host.Stop();
        return false;
    }
    void Flush() {
        transport->FlushPending();
        transport->Dispatch();
    }
    void OnDisconnected(IClient&) override {
        if (requestedClose || state==Status::Closing) {
            state=Status::Closed;
            error.clear();
        } else {
            state=Status::Dropped;
            error="The other player disconnected.";
        }
    }
    void OnEjectRequest(IClient&,IClient&) override {}
    void OnPayload(IClient& from,const gpg::MemBuffer<const char>& message) override {
        if (&from!=other) return;
        if (!message.Size()) requestedClose=true;
        else if (payload) payload(message);
        else if (!pendingPayload.Size()) pendingPayload=message;
        else Fail(Status::Failed,"Unexpected local player message.");
    }
    void OnGameSpeed(IClient&,int) override {}
    void OnWait(const ClientWait&) override {}
    void OnResume() override {}
};

// CClientManagerImpl releases the connector in its destructor. The binding
// needs to outlive that base even if the game closes its UI before the sim.
struct LocalPeer::Impl::ClientOwner {
    std::shared_ptr<Impl> impl;
    explicit ClientOwner(std::shared_ptr<Impl> state):impl(std::move(state)) {}
    ~ClientOwner() {
        impl->clients=nullptr;
        impl->other=nullptr;
        impl->transport.reset();
        if (impl->state<=Status::Closing) impl->state=Status::Closed;
    }
};

LocalPeer::LocalPeer(unsigned timeoutMs):mImpl(std::make_shared<Impl>(timeoutMs)) {}
LocalPeer::~LocalPeer() {
    mImpl->cancel={};
    mImpl->payload={};
    if (!Disconnected()) Cancel();
}

void LocalPeer::Attach(CNetTCPConnection& socket) {
    struct Bound final : private Impl::ClientOwner, CClientManagerImpl {
        explicit Bound(const std::shared_ptr<Impl>& state)
            : ClientOwner(state),CClientManagerImpl(2,0,true,state->transport) {}
    };
    auto& s=*mImpl;
    s.transport={s.owner.get(),[](CNetTCPConnector*){}};
    mClients=std::make_unique<Bound>(mImpl);
    s.owner.release();
    s.clients=mClients.get();
    s.clients->SetEvents(&s);
    for (unsigned seat=0;seat<2;++seat) {
        const char* name=seat?"Player 2":"Player 1";
        if (seat==Seat()) s.clients->AddLocal(name,seat,seat,seat);
        else s.other=s.clients->AddNet(name,seat,seat,seat,socket);
    }
    s.state=Status::Connecting;
}

bool LocalPeer::Listen() {
    auto& s=*mImpl;
    if (s.state!=Status::Idle) return false;
    s.host.hosting=true;
    s.owner=NET_MakeTCPConnector(s.host,0);
    if (!s.owner || !(s.port=s.owner->LocalPort()))
        return s.Fail(Status::Failed,"Cannot start the local listener.");
    s.state=Status::Listening;
    s.Arm();
    return true;
}

bool LocalPeer::Join(unsigned port) {
    auto& s=*mImpl;
    if (s.state!=Status::Idle) return false;
    if (!port || port>65535) return s.Fail(Status::Failed,"Invalid local port.");
    if (!s.host.Init()) return s.Fail(Status::Failed,"Cannot start the local connector.");
    s.host.target=s.port=port;
    s.owner=std::make_unique<CNetTCPConnector>(s.host,InvalidSocket);
    auto* peer=s.owner->Connect(localAddress,uint16_t(port));
    if (!peer) return s.Fail(Status::Failed,"Cannot join the local game.");
    Attach(*peer);
    s.Arm();
    return true;
}

unsigned LocalPeer::TimeoutMs() const { return unsigned(mImpl->timeout.count()); }
unsigned LocalPeer::Port() const { return mImpl->port; }
unsigned LocalPeer::Seat() const { return mImpl->host.hosting?0:1; }
LocalPeer::Status LocalPeer::State() const { return mImpl->state; }
bool LocalPeer::Ready() const { return State()==Status::Ready; }
bool LocalPeer::Disconnected() const { return State()>=Status::Closed; }
const std::string& LocalPeer::LastError() const { return mImpl->error; }
void LocalPeer::SetCancellation(std::function<bool()> cancel) { mImpl->cancel=std::move(cancel); }
void LocalPeer::SetPayloadHandler(Payload fn) {
    auto& s=*mImpl;
    s.payload=std::move(fn);
    if (s.payload && s.pendingPayload.Size()) {
        auto message=std::move(s.pendingPayload);
        s.pendingPayload={};
        s.payload(message);
    }
}

bool LocalPeer::Poll() {
    auto& s=*mImpl;
    if (s.state==Status::Idle || Disconnected()) return false;
    if (s.cancel && s.cancel()) { Cancel(); return false; }
    if (Disconnected()) return false;
    if ((s.state!=Status::Ready || s.pendingBeat) && Clock::now()>=s.deadline)
        return s.Fail(Status::TimedOut,"The local player did not respond in time.");
    if (s.state==Status::Listening) {
        s.owner->Poll();
        s.owner->FlushPending();
        uint32_t address=0;
        uint16_t port=0;
        if (!s.owner->Pending(address,port)) return true;
        if (address!=localAddress || !port)
            return s.Fail(Status::Failed,"Invalid local greeting.");
        auto* peer=s.owner->Accept(address,port);
        if (!peer) return s.Fail(Status::Failed,"Cannot accept the local game.");
        Attach(*peer);
    }
    s.clients->Poll();
    if (Disconnected()) return false;
    if (s.state==Status::Connecting) {
        auto* socket=static_cast<CNetTCPConnection*>(s.other->Connection());
        if (!socket || socket->GetState()==CNetTCPConnection::State::Failed)
            return s.Fail(Status::Failed,"Cannot connect to the local game.");
        if (socket->GetState()==CNetTCPConnection::State::Connected) {
            s.clients->Ready();
            s.state=Status::Waiting;
        }
    }
    if (s.state==Status::Waiting && s.clients->EveryoneReady()) s.state=Status::Ready;
    s.Flush();
    return true;
}

bool LocalPeer::PollBeat(unsigned beat) {
    auto& s=*mImpl;
    if (!Ready() || !beat) return false;
    if (s.pendingBeat!=beat) {
        s.pendingBeat=beat;
        s.Arm();
    }
    if (!Poll() || s.clients->AvailableBeat()<beat) return false;
    s.pendingBeat=0;
    return true;
}

bool LocalPeer::WaitReady() {
    while (!Ready()) {
        if (!Poll()) return false;
        if (!Ready()) Sleep(1);
    }
    return true;
}

std::unique_ptr<IClientManager> LocalPeer::TakeClients() {
    if (!Ready()) return {};
    return std::move(mClients);
}

bool LocalPeer::SendPayload(const void* data,unsigned size) {
    if (!Ready() || !data || !size || size>65532) return false;
    mImpl->other->SendPayload(data,size);
    mImpl->Flush();
    return true;
}

void LocalPeer::Close() {
    auto& s=*mImpl;
    if (Disconnected() || s.state==Status::Closing) return;
    if (!Ready()) { Cancel(); return; }
    s.state=Status::Closing;
    s.Arm();
    s.other->SendPayload(nullptr,0);
    if (auto* c=s.other->Connection()) c->CloseSend();
    s.Flush();
}

void LocalPeer::Cancel() {
    if (!Disconnected()) mImpl->Fail(Status::Cancelled,"Cancelled the local game.");
}
} // namespace Moho
