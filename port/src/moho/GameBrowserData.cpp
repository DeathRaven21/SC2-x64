#include "GameBrowserData.h"
#include "GSMDataCopy.h"
#include "gpg/Time.h"
#include <stdexcept>

namespace Moho {
GameBrowserData::~GameBrowserData() { ReleaseCallbacks(); }
std::weak_ptr<GameBrowserData::CallbackTarget> GameBrowserData::Target(GameBrowser* menu) {
    if (!callbacks) callbacks=std::make_shared<CallbackTarget>();
    std::lock_guard lock(callbacks->mutex);
    callbacks->data=this;
    if (menu) callbacks->menu=menu;
    return callbacks;
}
void GameBrowserData::ReleaseCallbacks() {
    if (!callbacks) return;
    std::lock_guard lock(callbacks->mutex);
    callbacks->menu=nullptr;
    callbacks->data=nullptr;
}
std::function<void(const GSMGameData&)> GameBrowserData::Receiver(bool second) {
    return [target=Target(),second](const GSMGameData& game) {
        if (auto receiver=target.lock()) {
            std::lock_guard lock(receiver->mutex);
            if (receiver->data) receiver->data->Receive(second,game);
        }
    };
}

std::int64_t GameBrowserData::Now() const {
    return clock?clock():gpg::time::GetTicks();
}

void GameBrowserData::CheckSize(const Listings& list) {
    if (list.size()>=0x8ad8f1) throw std::length_error("map/set<T> too long");
}

bool GameBrowserData::Receive(bool second,const GSMGameData& game) {
    std::lock_guard lock(mutex);
    auto& list=games[second];
    const Id key=game.mUnknown38;
    auto it=list.find(key);
    if (it==list.end()) {
        Game entry;
        entry.ticks=Now();
        gsm::AssignGame(entry.settings,game);
        entry.locked=game.mUnknown17C;
        entry.id=key;
        CheckSize(list);
        list.emplace(key,std::move(entry));
    } else {
        auto& entry=it->second;
        gsm::AssignGame(entry.settings,game);
        entry.ticks=Now();
        entry.locked=game.mUnknown17C;
        entry.id=key;
    }
    changed[second]=true;
    return true;
}

GameBrowserData::Game& GameBrowserData::GetGame(bool second,Id key) {
    auto& list=games[second];
    auto it=list.lower_bound(key);
    if (it!=list.end() && it->first==key) return it->second;
    auto ticks=Now();
    CheckSize(list);
    auto& entry=list.try_emplace(it,key)->second;
    entry.ticks=ticks;
    return entry;
}

void GameBrowserData::JoinResult(bool success,unsigned error) {
    std::lock_guard lock(mutex);
    if (success) status=2;
    else {
        status=3;
        reason=error;
    }
}
} // namespace Moho