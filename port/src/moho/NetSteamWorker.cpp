#include "NetSteamWorker.h"
#include "gpg/Log.h"
#include <cstring>
#include <stdexcept>
#include <thread>
#include <utility>

namespace Moho {

void SteamWorkerHost::Launch(Work work) { std::thread(std::move(work)).detach(); }

CNetSteamConnector* CNetSteamConnector::Create(std::shared_ptr<SteamWorkerHost> host,
                                             const SteamSettings& settings) {
    if (!host) throw std::invalid_argument("missing Steam worker host");
    auto owner=std::shared_ptr<CNetSteamConnector>(new CNetSteamConnector(*host,settings));
    owner->mWorker=std::move(host);
    auto& platform=*owner->mWorker;
    owner->RegisterCallbacks();
    platform.CreateSignal();
    owner->mStart=platform.Ticks();
    std::lock_guard<std::recursive_mutex> guard(owner->mMutex);
    owner->mEpoch=platform.FileTime()/10;
    owner->mSelf=owner;
    platform.Launch([owner] { owner->Run(); });
    return owner.get();
}
CNetSteamConnector::~CNetSteamConnector() {
    mConnections.clear();
    mPacketLog.Close();
    UnregisterCallbacks();
}
void CNetSteamConnector::RegisterCallbacks() {
    mRequest=std::make_unique<SteamSessionCallback>(*this,SteamSessionCallback::Request);
    mFailure=std::make_unique<SteamSessionCallback>(*this,SteamSessionCallback::Failure);
    for (auto* handler:{mRequest.get(),mFailure.get()}) {
        mWorker->Register(*handler);
        handler->mRegistered=true;
    }
}
void CNetSteamConnector::UnregisterCallbacks() noexcept {
    for (auto* handler:{mFailure.get(),mRequest.get()}) {
        if (handler && handler->mRegistered) {
            handler->mRegistered=false;
            mWorker->Unregister(*handler);
        }
    }
}

void SteamSessionCallback::Run(const void* payload) {
    uint64_t id;
    std::memcpy(&id,payload,sizeof id);
    if (mType==Request) mOwner.SessionRequest(id);
    else mOwner.SessionFailed(id,static_cast<const uint8_t*>(payload)[8]);
}
void CNetSteamConnector::SessionRequest(uint64_t id) {
    gpg::LOG_Printf("CNetSteamConnector::OnP2PSessionRequest: %d",int32_t(id));
    mWorker->AcceptSession(id);
}
void CNetSteamConnector::SessionFailed(uint64_t id,uint8_t error) {
    // A queued event can outlive the last service pass.
    mWorker->Post([weak=mSelf,id,error] {
        if (auto connector=weak.lock())
            static_cast<CNetSteamConnector&>(*connector).ProcessFailure(id,error);
    });
}
void CNetSteamConnector::ProcessFailure(uint64_t id,uint8_t error) {
    std::lock_guard<std::recursive_mutex> guard(mMutex);
    static const char* names[]={"None","Not Running Game","No Rights","Not Logged In","Timed Out"};
    gpg::LOG_Printf("CNetSteamConnector::ProcessP2PSessionConnectFail: %d, error = %u (%s)",
                    int32_t(id),unsigned(error),error<5 ? names[error] : "Unknown");
    if (error==0 || error==4) return;
    for (auto& c:mConnections)
        if (uint32_t(c.mId)==uint32_t(id) && !c.mDisconnected) c.Disconnect();
}

void CNetSteamConnector::Release() {
    std::lock_guard<std::recursive_mutex> guard(mMutex);
    if (mStopping) return;
    mStopping=true;
    for (auto& c:mConnections) c.Disconnect();
    UnregisterCallbacks();
    mHost.Wake();
}

void CNetSteamConnector::Run() {
    mWorker->SetupWorker("CNetSteamConnector for port 0",2);
    std::unique_lock<std::recursive_mutex> lock(mMutex);
    for (;;) {
        mWorker->RunCallbacks();
        mLogging=mWorker->PacketLogEnabled();
        if (!mLogging) mPacketLog.Close();
        ReceivePackets();
        auto delay=SendPackets();
        if (mStopping && !mPolling) {
            mConnections.remove_if([](const CNetSteamConnection& c){ return c.mRemove; });
            if (mConnections.empty()) return;
        }
        lock.unlock();
        mWorker->Wait(delay);
        lock.lock();
        mWorker->Reset();
    }
}

} // namespace Moho
