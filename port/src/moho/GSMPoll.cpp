#include "GSMUpdate.h"
#include "GSMConnectionAdapter.h"
#include "GSMDeferredPeers.h"
#include "GameSessionManager.h"
#include "NetConnector.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <algorithm>
#include <climits>
#include <vector>

namespace Moho {
void GSMConnection::Poll(float seconds,SessionExit& exit,const GSMUpdateServices& host) {
    ProcessEvents(exit,host);
    std::unique_lock lock(mMutex);
    auto& adapter=Adapter();
    if (auto connector=mConnector.lock()) {
        if (mLobby && mLobby->mode==3) {
            std::uint64_t id=0;
            while (connector->Pending(id)) {
                auto* peer=connector->Accept(id);
                if (!peer) continue;
                if (!adapter.hooks.providerReady || !adapter.hooks.providerReady()) {
                    peer->Disconnect();
                    continue;
                }
                gpg::LOG_Printf("ConnectionAdapter: game connection from %s[0x%08x].",
                                peer->AddressString().c_str(),unsigned(id));
                adapter.AddPending(*peer,gpg::time::GetTicks());
            }
        } else {
            std::uint32_t address=0;
            std::uint16_t port=0;
            while (connector->Pending(address,port)) {
                auto* peer=connector->Accept(address,port);
                if (!peer) continue;
                gpg::LOG_Printf("ConnectionAdapter: game connection from %s.",peer->AddressString().c_str());
                adapter.AddPending(*peer,gpg::time::GetTicks());
            }
        }
    }

    if (mPhase>=1 && mPhase<=3) {
        // Disconnect callbacks can mutate the peer lists. Collect failures
        // first and repeat the lookup immediately before each notification.
        GSMDeferredPeers stale;
        for (auto* peer:adapter.mPending) {
            auto found=adapter.mTimers.find(peer);
            if (found==adapter.mTimers.end()) {
                gpg::LOG_Printf("ERROR: We do not have a pending timer for connection to %s",
                                peer->AddressString().c_str());
            } else {
                auto since=std::uint64_t(gpg::time::GetTicks())-found->second;
                if (gpg::time::TicksToMilliseconds(std::int64_t(since))<=10000.0) continue;
                gpg::LOG_Printf("ERROR: Connection Adapter timed out trying to connect to %s",
                                peer->AddressString().c_str());
                adapter.mTimers.erase(found);
            }
            gpg::LOG_Printf("ERROR: Closing the sucker down");
            stale.push_back(peer);
        }
        bool failed=false;
        {
            auto connector=mConnector.lock();
            while (!stale.empty()) {
                auto* peer=stale.front();
                stale.pop_front();
                auto it=std::find(adapter.mPending.begin(),adapter.mPending.end(),peer);
                if (it!=adapter.mPending.end()) {
                    if (mPhase==3) {
                        auto id=adapter.mIds.find(peer);
                        if (id!=adapter.mIds.end()) adapter.SendFailure(id->second);
                        else gpg::LOG_Printf("ERROR: We were unable to find a uid for a peer we failed to connect to.");
                    }
                    adapter.mPending.erase(it);
                    if (connector) peer->Disconnect();
                }
                if (mPhase==2) failed=true;
            }
        }
        {
            auto connector=mConnector.lock();
            std::vector<unsigned> expired;
            for (auto& [id,peer]:mPeers)
                if (!connector || (peer && peer->LastReceiveAge()>10000.f)) expired.push_back(id);
            for (auto id:expired) {
                if (!Peer(id)) continue;
                if (mPhase==1) {
                    const auto* player=mCurrent?mCurrent->FindPlayer(id):nullptr;
                    if (player) {
                        auto copy=*player;
                        Remove(copy,0x80);
                    }
                    continue;
                }
                auto lobby=mLobby;
                const bool lostHost=id==(lobby?lobby->hostId:0);
                if (!lostHost) adapter.SendFailure(id);
                if (mCurrent && lobby && lobby->removeProvider) {
                    if (auto* player=mCurrent->FindPlayer(id)) lobby->removeProvider(*player);
                }
                if (lobby && lobby->removeVoice) lobby->removeVoice(id);
                mPeers.erase(id);
                if (lostHost && mCurrent) {
                    auto* manager=mCurrent;
                    auto owner=manager->weak_from_this().lock();
                    lock.unlock();
                    manager->NotifyState5();
                    lock.lock();
                }
            }
        }
        if (failed) {
            if (adapter.mReportFailure && adapter.hooks.joinResult)
                adapter.hooks.joinResult(false,0x80,nullptr);
            adapter.FailedJoin(0x80);
        }
    }

    auto& test=adapter.mTest;
    if (test.duration>0) {
        test.duration-=seconds;
        const double count=double(test.messagesPerSecond)*double(seconds)+1.0;
        int packets=count>0 && count<double(INT_MAX)+1.0?int(count):0;
        for (int i=0;i<packets;++i) Broadcast(CMessage(0x9d));
    }
    if (host.updateProvider) host.updateProvider(seconds);
    auto connector=mConnector;
    lock.unlock();
    if (auto active=connector.lock()) active->Poll();
    if (host.isPlatformAvailable?host.isPlatformAvailable():host.platformAvailable) {
        if (host.runCallbacks) host.runCallbacks();
        if (host.refreshProvider) host.refreshProvider();
    }
    lock.lock();
    while (!adapter.mEstablished.empty()) {
        auto id=adapter.mEstablished.front();
        if (host.established) host.established(id);
        adapter.mEstablished.pop_front();
    }
    lock.unlock();
    if (host.updateVoice) host.updateVoice();
    lock.lock();
    auto* current=mCurrent;
    auto owner=current?current->weak_from_this().lock():nullptr;
    lock.unlock();
    if (current) {
        if (host.updateManager) host.updateManager(*current,seconds);
        else current->SessionUpdate(seconds);
    }
}
} // namespace Moho
