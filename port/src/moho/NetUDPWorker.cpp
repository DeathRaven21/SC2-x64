#include "NetUDPWorker.h"
#include "gpg/Str.h"
#include <stdexcept>

namespace Moho {

CNetUDPConnector* CNetUDPConnector::Create(std::shared_ptr<NetUDPWorkerHost> host,
        uint16_t port,const std::weak_ptr<INetNATTraversalProvider>& provider,
        const UDPSettings& settings) {
    if (!host) throw std::invalid_argument("missing UDP worker host");
    if (!host->Init()) return nullptr;
    const auto socket=host->Socket(2,2,17);
    if (socket==InvalidSocket) {
        if (settings.debug) host->Log(gpg::STR_Printf(
            "NET_MakeUDPConnector: socket() failed: %s",host->Error()).c_str());
        return nullptr;
    }
    struct Pending {
        NetUDPWorkerHost& host;
        NetSocket socket;
        void* event=nullptr;
        ~Pending() {
            if (socket!=InvalidSocket) host.Close(socket);
            if (event) host.CloseSocketEvent(event);
        }
    } pending{*host,socket};
    if (host->Nonblocking(socket,true)==-1) {
        if (settings.debug) host->Log(gpg::STR_Printf(
            "NET_MakeUDPConnector: ioctlsocket(FIONBIO) failed: %s",host->Error()).c_str());
        return nullptr;
    }
    if (host->Bind(socket,0,port)==-1) {
        if (settings.debug) host->Log(gpg::STR_Printf(
            "NET_MakeUDPConnector: bind(%d) failed: %s",int(port),host->Error()).c_str());
        return nullptr;
    }

    pending.event=host->CreateSocketEvent();
    auto owner=std::shared_ptr<CNetUDPConnector>(
        new CNetUDPConnector(*host,socket,pending.event,0,settings));
    owner->mWorker=host;
    pending.socket=InvalidSocket;
    pending.event=nullptr;
    owner->mProvider=provider;
    {
        std::lock_guard<std::recursive_mutex> lock(owner->mMutex);
        owner->mEpoch=host->FileTime()/10;
        host->EventSelect(socket,owner->mSocketEvent,3);
        owner->mSelf=owner;
        host->Launch([owner] { owner->Run(); });
    }
    if (auto nat=provider.lock()) {
        try {
            nat->Register(owner->LocalPort(),std::weak_ptr<INetNATTraversalHandler>(owner));
        } catch (...) {
            // The worker was scheduled before the NAT callback. Arrange
            // for it to drain without re-entering a failed registration.
            std::lock_guard<std::recursive_mutex> lock(owner->mMutex);
            owner->mProvider.reset();
            owner->Release();
            throw;
        }
    }
    return owner.get();
}

CNetUDPConnector::~CNetUDPConnector() {
    mConnections.clear();
    if (mWorker) mWorker->Close(mSocket);
    mLog.Close();
    if (mWorker && mSocketEvent) mWorker->CloseSocketEvent(mSocketEvent);
}

void CNetUDPConnector::Release() {
    auto keepAlive=mSelf.lock();
    std::unique_lock<std::recursive_mutex> lock(mMutex);
    auto nat=mProvider.lock();
    if (nat) {
        lock.unlock();
        nat->Register(LocalPort(),{});
        lock.lock();
    }
    mProvider.reset();
    for (auto& c:mConnections) c.Disconnect();
    mStopping=true;
    Wake();
}

void CNetUDPConnector::Run() {
    mWorker->SetupWorker(gpg::STR_Printf("CNetUDPConnector for port %d",int(LocalPort())).c_str(),2);
    std::unique_lock<std::recursive_mutex> lock(mMutex);
    for (;;) {
        mLogging=mWorker->PacketLogEnabled();
        if (!mLogging) mLog.Close();
        ReceivePackets();
        unsigned delay=SendPackets();
        if (mStopping && !mPolling) {
            mConnections.remove_if([](const CNetUDPConnection& c) { return c.mRemove; });
            if (mConnections.empty()) return;
        }
        int64_t before=mSettings.debug>=3?Now():0;
        lock.unlock();
        mWorker->Wait(mSocketEvent,delay,true);
        lock.lock();
        if (before) Now();
        mWorker->ResetSocketEvent(mSocketEvent);
    }
}

} // namespace Moho
