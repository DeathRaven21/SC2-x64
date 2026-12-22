#include "GameSessionManager.h"
#include "GSMDataCopy.h"
#include <utility>

bool GameSessionManager::AddListener(int kind,Listener callback) {
    std::lock_guard lock(mMutex);
    if (!callback) return false;
    auto entry=std::make_shared<const Listener>(std::move(callback));
    mListeners[kind].push_back(std::move(entry));
    return true;
}
bool GameSessionManager::CheckListener(int kind,const Listener& callback) const {
    std::lock_guard lock(mMutex);
    // PC 0xad5090 discards a temporary copy. A non-null callback and
    // an existing event suffice, even when that callback was never added.
    return callback && mListeners.count(kind)!=0;
}
GameSessionManager::ListenerList GameSessionManager::Listeners(int kind) const {
    std::lock_guard lock(mMutex);
    auto it=mListeners.find(kind);
    return it==mListeners.end()?ListenerList{}:it->second;
}
bool GameSessionManager::Notify(const Event& event) const {
    // A callback can register another listener. Only callbacks present at
    // the beginning of this dispatch receive the current event.
    for (auto& fn:Listeners(event.kind)) {
        bool accepted=(*fn)(event);
        if (event.kind==Event::CheckPlayer && !accepted) return false;
    }
    return true;
}
int GameSessionManager::SessionState() const {
    std::lock_guard lock(mMutex);
    return mState;
}
void GameSessionManager::NotifyGameEnded() const {
    Notify(Event(Event::GameEnded));
}
void GameSessionManager::NotifyJoin(bool success,unsigned reason,const GSMGameData& game,
                                    const GSMPlayerData& player) {
    if (success) {
        std::lock_guard lock(mMutex);
        Moho::gsm::AssignGame(mGame,game);
        mLocalIndex=player.mUnknown10;
        mState=1;
    }
    Event event{Event::JoinResult};
    event.success=success;
    event.value=reason;
    Notify(event);
}
void GameSessionManager::NotifyState5() {
    std::lock_guard lock(mMutex);
    mState=0;
    Notify(Event(Event::State5));
}
void GameSessionManager::NotifyState6() {
    std::lock_guard lock(mMutex);
    mState=0;
    Notify(Event(Event::State6));
}
bool GameSessionManager::NotifyRemoved(const GSMPlayerData& player,unsigned reason) const {
    Event event{Event::PlayerRemoved};
    event.player=&player;
    event.value=reason;
    return Notify(event);
}
bool GameSessionManager::NotifyHost(bool success,unsigned reason) const {
    Event event{Event::HostResult};
    event.success=success;
    event.value=reason;
    return Notify(event);
}
bool GameSessionManager::NotifyPlayer(unsigned id) const {
    Event event{Event::PlayerNotice};
    event.value=id;
    return Notify(event);
}
