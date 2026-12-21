#include "ClientManager.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {
namespace {
using Lock=std::lock_guard<std::recursive_mutex>;

std::string List(const BVIntSet& values) {
    std::string text;
    for (auto i=values.GetNext(~0u);i!=values.Max();i=values.GetNext(i)) {
        if (!text.empty()) text+=',';
        text+=std::to_string(int(i));
    }
    return text;
}
const char* Bool(bool value) { return value ? "true" : "false"; }
}

std::string ClientWait::ToString() const {
    static const char* names[]={"nothing","readiness","data","ack"};
    std::string result=mReason<4 ? names[mReason] : "";
    result+=gpg::STR_Printf(" %u",mBeat);
    if (mClients.Count()) result+=" ("+List(mClients)+")";
    if (mReason!=Nothing) result+=gpg::STR_Printf(" %.1fms",double(mMilliseconds));
    return result;
}

IClient::IClient(const char* name,unsigned index,unsigned id)
    : mNickname(name),mIndex(index),mId(id) {}

CClientBase::CClientBase(CClientManagerImpl& manager,const char* name,unsigned index,
                         unsigned id,const BVIntSet& sources,unsigned source)
    : IClient(name,index,id),mManager(manager),mValidCommandSources(sources),
      mCommandSource(source),mLatestAckReceived(manager.ClientCount()) {}

bool CClientBase::Active() const {
    Lock guard(mManager.mMutex);
    return !mEjectPending;
}
ClientBeat CClientBase::QueuedBeat() const {
    Lock guard(mManager.mMutex);
    return mQueuedBeat;
}
const std::vector<ClientBeat>& CClientBase::LatestAckReceived() const {
    Lock guard(mManager.mMutex);
    return mLatestAckReceived;
}
ClientBeat CClientBase::LatestBeatDispatchedRemote() const {
    Lock guard(mManager.mMutex);
    return mLatestBeatDispatchedRemote;
}
ClientBeat CClientBase::AvailableBeatRemote() const {
    Lock guard(mManager.mMutex);
    return mAvailableBeatRemote;
}
int CClientBase::SpeedLimit() const {
    Lock guard(mManager.mMutex);
    return mSpeedLimit;
}
void CClientBase::SendPayload(const void* data,unsigned size) {
    CMessage message(0x37);
    if (size) message.Append(static_cast<const char*>(data),size);
    Send(message);
}

bool CClientBase::HasQueued(ClientBeat beat) const {
    return mEjected || mEjectPending || !BeatAfter(beat,mQueuedBeat);
}

bool CClientBase::HasAcks(ClientBeat beat) const {
    if (mEjected || mEjectPending) return true;
    for (unsigned i=0;i<mLatestAckReceived.size();++i) {
        auto* other=mManager.Client(i);
        if (!other) return false;
        if (other->mEjected) continue;
        if (other->mEjectPending && !BeatBefore(beat,other->EjectBeat())) continue;
        if (BeatBefore(mLatestAckReceived[i],beat)) return false;
    }
    return true;
}

void CClientBase::Eject() {
    Lock guard(mManager.mMutex);
    if (mEjectPending) return;
    mEjectPending=mReady=true;
    OnEject();
    mManager.Eject(*this,mQueuedBeat);
}

void CClientBase::RequestEject(IClient& from,ClientBeat beat) {
    for (auto& r:mEjectRequests) {
        if (r.mRequester!=&from) continue;
        if (BeatBefore(beat,r.mAfterBeat)) r.mAfterBeat=beat;
        return;
    }
    mEjectRequests.push_back({&from,beat});
}
ClientBeat CClientBase::EjectBeat() const {
    auto result=mQueuedBeat;
    for (const auto& r:mEjectRequests)
        if (BeatBefore(r.mAfterBeat,result)) result=r.mAfterBeat;
    return result;
}
void CClientBase::RemoveRequester(const IClient& from) {
    auto first=std::remove_if(mEjectRequests.begin(),mEjectRequests.end(),
                               [&](const auto& r) { return r.mRequester==&from; });
    mEjectRequests.erase(first,mEjectRequests.end());
}
void CClientBase::EjectRequesters(gpg::fastvector<IClient*>& out) const {
    Lock guard(mManager.mMutex);
    out.ResetStorage();
    for (auto& r:mEjectRequests) {
        auto* p=r.mRequester;
        out.InsertRange(out.end(),&p,&p+1);
    }
}

void CClientBase::DumpFields() const {
    gpg::LOG_Printf("      mNickname=\"%s\"",mNickname.c_str());
    gpg::LOG_Printf("      mIndex=%d",int(mIndex));
    gpg::LOG_Printf("      mValidCommandSources={%s}",List(mValidCommandSources).c_str());
    gpg::LOG_Printf("      mCommandSource=%d",int(mCommandSource));
    gpg::LOG_Printf("      mReady=%s",Bool(mReady));
    gpg::LOG_Printf("      mPipe.GetLength()=%d",int(mPipe.Buffered()));
    gpg::LOG_Printf("      mQueuedBeat=%d",int(mQueuedBeat));
    gpg::LOG_Printf("      mDispatchedBeat=%d",int(mDispatchedBeat));
    gpg::LOG_Printf("      mAvailableBeatRemote=%d",int(mAvailableBeatRemote));
    std::string list;
    for (auto beat:mLatestAckReceived) {
        if (!list.empty()) list+=',';
        list+=std::to_string(int(beat));
    }
    gpg::LOG_Printf("      mLatestAckReceived=[%s]",list.c_str());
    gpg::LOG_Printf("      mLatestBeatDispatchedRemote=%d",int(mLatestBeatDispatchedRemote));
    gpg::LOG_Printf("      mEjectPending=%s",Bool(mEjectPending));
    gpg::LOG_Printf("      mEjected=%s",Bool(mEjected));
    gpg::LOG_Printf("      mEjectRequests.size()=%d",int(mEjectRequests.size()));
    for (unsigned i=0;i<mEjectRequests.size();++i) {
        auto& r=mEjectRequests[i];
        gpg::LOG_Printf("      mEjectRequests[%d]:",int(i));
        gpg::LOG_Printf("        mRequester=%d [\"%s\"]",int(r.mRequester->mIndex),
                        r.mRequester->mNickname.c_str());
        gpg::LOG_Printf("        mAfterBeat=%d",int(r.mAfterBeat));
    }
}
void CNullClient::Dump() const {
    gpg::LOG_Printf("    CNullClient 0x%08x:",unsigned(std::uintptr_t(this)));
    DumpFields();
}
} // namespace Moho
