#include "SteamCallbackQueue.h"
#include "gpg/Log.h"
#include <stdexcept>
#include <utility>

namespace Moho {
void SteamCallbackQueue::CheckPush(std::size_t count,unsigned first) {
    // The x86 deque has four callback pointers per block. When appending
    // the first pointer of a block it requires one spare block in the map.
    constexpr std::size_t maxBlocks=0x0fffffff;
    if (count>=4*(maxBlocks-1)+((4-first)&3)) throw std::length_error("deque<T> too long");
}
void SteamCallbackQueue::Post(Work work) {
    std::lock_guard lock(mMutex);
    CheckPush(mQueue.size(),mFirst);
    mQueue.push_back(std::move(work));
}
bool SteamCallbackQueue::Empty() const {
    std::lock_guard lock(mMutex);
    return mQueue.empty();
}
std::size_t SteamCallbackQueue::Count() const {
    std::lock_guard lock(mMutex);
    return mQueue.size();
}
void SteamCallbackQueue::Dispatch() {
    std::lock_guard lock(mMutex);
    while (!mQueue.empty()) {
        auto run=std::move(mQueue.front());
        mQueue.pop_front();
        mFirst=mQueue.empty()?0:(mFirst+1)&3;
        if (run) run();
    }
}

void SteamLobbyEvents::LaunchedFromInvite(Id lobby) {
    Post(&Handlers::launchedFromInvite,lobby);
}
void SteamLobbyEvents::OnInviteAccepted(Id lobby,Id sender) {
    Post(&Handlers::inviteAccepted,sender,lobby);
}
void SteamLobbyEvents::OnLobbyEntered(Id lobby,unsigned response,bool ioFailure) {
    gpg::LOG_Printf("SteamConnObject::OnLobbyEntered: %s",ioFailure?"failure":"success");
    Post(&Handlers::lobbyEntered,lobby,ioFailure || response!=1);
}
void SteamLobbyEvents::OnLobbyCreated(Id lobby,unsigned result,bool ioFailure) {
    gpg::LOG_Printf("SteamConnObject::OnLobbyCreated: %s",ioFailure?"failure":"success");
    Post(&Handlers::lobbyCreated,lobby,result);
}
} // namespace Moho
