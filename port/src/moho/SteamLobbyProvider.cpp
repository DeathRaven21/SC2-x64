#include "SteamLobbyProvider.h"
#include "GSMUpdate.h"

namespace Moho {
SteamLobbyProvider::SteamLobbyProvider(Services s,std::weak_ptr<GSMConnection> link) {
    s.BindConnection(std::move(link));
    mOwner=std::make_shared<SteamConnObject>(std::move(s));
}

GSMLobby::Factories::SteamForLink SteamLobbyProvider::Factory(Services s) {
    return [s=std::move(s)](std::weak_ptr<GSMConnection> link) {
        return std::make_unique<SteamLobbyProvider>(s,std::move(link));
    };
}

void SteamLobbyProvider::Bind(GSMUpdateServices& update) const {
    auto weak=Owner();
    SteamConnObject::BindJoin(update,weak);
    update.playerName=[weak] {
        auto p=weak.lock();
        return p && p->Connected()?p->PlayerName():std::string("Default");
    };
    update.userId=[weak] {
        auto p=weak.lock();
        return p?p->Player().userID():SteamConnObject::Id{};
    };
    update.platformAvailable=HasProfile();
    update.isPlatformAvailable=[weak] {
        auto p=weak.lock();
        return p && p->Connected();
    };
    update.updateProvider=[weak](float seconds) { if (auto p=weak.lock()) p->Update(seconds); };
    update.runCallbacks=[weak] { if (auto p=weak.lock()) p->RunCallbacks(); };
    update.refreshProvider=[weak] { if (auto p=weak.lock()) p->Queue().Dispatch(); };
}

bool SteamLobbyProvider::Ready() const {
    // Only the host accepts incoming joins. A joined client is state 5.
    return mOwner->Snapshot().state==3;                                      // 0xb0b180
}
} // namespace Moho
