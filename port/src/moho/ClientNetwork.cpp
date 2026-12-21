#include "ClientManager.h"
#include "gpg/Log.h"
#include <set>

namespace Moho {
namespace {
using Lock=std::lock_guard<std::recursive_mutex>;
}

CNetClient::CNetClient(CClientManagerImpl& manager,const char* name,unsigned index,unsigned id,
                       const BVIntSet& sources,unsigned source,INetConnection& connection)
    : CClientBase(manager,name,index,id,sources,source),mConnection(&connection) {
    connection.Register(0,50,*this);
    connection.Register(50,60,*this);
    connection.Register(110,120,*this);
}
float CNetClient::Latency() const {
    Lock guard(mManager.mMutex);
    return mConnection ? mConnection->Latency() : 0;
}
float CNetClient::LastReceiveAge() const {
    Lock guard(mManager.mMutex);
    return mConnection ? mConnection->LastReceiveAge() : -1;
}
void CNetClient::Send(const CMessage& message) {
    Lock guard(mManager.mMutex);
    if (mConnection) {
        mManager.Record(0,int(message.Size()));
        mConnection->Send(message);
    }
}
void CNetClient::Receive(CMessage& message,CMessageDispatcher&) {
    Lock guard(mManager.mMutex);
    mManager.Record(1,int(message.Size()));
    Process(message);
}
void CNetClient::OnEject() {
    if (mConnection) {
        mConnection->Disconnect();
        mConnection=nullptr;
    }
}
void CNetClient::Dump() const {
    gpg::LOG_Printf("    CNetClient 0x%08x:",unsigned(std::uintptr_t(this)));
    DumpFields();
}

CNetClient* CClientManagerImpl::AddNet(const char* name,unsigned index,unsigned id,
                                      unsigned source,INetConnection& connection) {
    BVIntSet valid;
    valid.Add(source);
    ResetAck(index);
    auto client=std::make_unique<CNetClient>(*this,name,index,id,valid,source,connection);
    auto result=client.get();
    mClients[index]=std::move(client);
    return result;
}

bool CClientManagerImpl::CheckTimeouts() {
    Lock guard(mMutex);
    // The original clears two static ordered sets at entry. A concurrent
    // second manager can use its own sets without sharing scratch state.
    std::set<unsigned> active;
    std::set<std::pair<unsigned,unsigned>> requests;
    bool waiting=false;
    for (auto& c:mClients) {
        if (!c || !c->Active()) continue;
        if (c->LastReceiveAge()>10000.0f) {
            c->Eject();
            mLastDisconnectedId=c->mId;
            continue;
        }
        active.insert(c->mIndex);
        gpg::fastvector_n<IClient*,2> requesters;
        c->EjectRequesters(requesters);
        for (auto* from:requesters) requests.emplace(c->mIndex,from->mIndex);
        if (c->LastReceiveAge()>5000.0f) waiting=true;
    }
    for (auto [target,from]:requests)
        if (active.count(target) && active.count(from)) waiting=true;
    return waiting;
}

void CClientManagerImpl::Dump() const {
    Lock guard(mMutex);
    gpg::LOG_Printf("CClientManagerImpl 0x%08x:",unsigned(std::uintptr_t(this)));
    gpg::LOG_Printf("  mWeAreReady=%s",mWeAreReady ? "true" : "false");
    gpg::LOG_Printf("  mEveryoneIsReady=%s",mEveryoneIsReady ? "true" : "false");
    gpg::LOG_Printf("  mDispatchedBeat=%d",int(mDispatchedBeat));
    gpg::LOG_Printf("  mAvailableBeat=%d",int(mAvailableBeat));
    gpg::LOG_Printf("  mFullyQueuedBeat=%d",int(mFullyQueuedBeat));
    gpg::LOG_Printf("  mPartiallyQueuedBeat=%d",int(mPartiallyQueuedBeat));
    gpg::LOG_Printf("  mGameSpeedClock=%d",mGameSpeedClock);
    gpg::LOG_Printf("  mGameSpeedRequester=%d",int(mGameSpeedRequester));
    gpg::LOG_Printf("  mGameSpeed=%d",mGameSpeed);
    gpg::LOG_Printf("  mClients.size()=%d",int(mClients.size()));
    for (unsigned i=0;i<ClientCount();++i) {
        gpg::LOG_Printf("  mClients[%d]:",int(i));
        if (mClients[i]) mClients[i]->Dump();
    }
    if (auto connector=mConnector.lock()) connector->Dump();
    else gpg::LOG_Printf("  mConnector=NULL");
}
} // namespace Moho
