#include "InviteAccepter.h"
#include "GSMPlayerData.h"
#include "SessionExit.h"
#include "gpg/Log.h"
#include <utility>

namespace Moho {
InviteAccepter::InviteAccepter(Services provider)
    :AsyncThreadedNetworkCall(std::move(provider.worker)),mProvider(std::move(provider)) {}
InviteAccepter::~InviteAccepter() { Stop(); }
void InviteAccepter::NameThread() { SetThreadName("InviteAccepter"); }
bool InviteAccepter::Busy() const {
    if (Current()!=Status::Running) return false;
    gpg::LOG_Printf("Attempt to accept invite while invite acceptance is already in progress");
    return true;
}
void InviteAccepter::Begin() { Start(); }
bool InviteAccepter::Accept(Id lobby) {
    std::lock_guard lock(mMutex);
    if (Busy()) return false;
    // This overload leaves the previous sender in place.
    mLobby=lobby;
    mDirect=true;
    Begin();
    return true;
}
bool InviteAccepter::Accept(Id sender,Id lobby) {
    std::lock_guard lock(mMutex);
    if (Busy()) return false;
    mSender=sender;
    mLobby=lobby;
    mDirect=false;
    Begin();
    return true;
}
void InviteAccepter::SetReady(bool ready) {
    std::lock_guard lock(mMutex);
    mReady=ready;
}
void InviteAccepter::Execute() {
    std::lock_guard lock(mMutex);
    if (mProvider.exit) mExitSequence=mProvider.exit->Request(1,false);
    else mStatus=Status::Failed;
}
void InviteAccepter::Poll() {
    std::lock_guard lock(mMutex);
    if (mProvider.exit->Done()<mExitSequence || !mProvider.canAccept ||
        !mProvider.canAccept() || !mReady) return;
    GSMPlayerData player;
    auto local=mProvider.local?mProvider.local():FrontendPlayer{};
    if (local.userID) player.mId=static_cast<long long>(local.userID());
    player.mUnknown40=local.PlatformName().Text();
    if (mProvider.queue)
        mProvider.queue(mLobby,mSender,mDirect?1u:0u,player,local.platform);
    mStatus=Status::Complete;
}
} // namespace Moho
