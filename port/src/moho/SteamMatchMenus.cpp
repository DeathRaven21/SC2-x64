#include "SteamMatchMenus.h"
#include "GSMHookSet.h"
#include "MainMenu.h"
#include "RankedMenu.h"
#include "SteamLobbyProvider.h"
#include <atomic>
#include <utility>

namespace Moho {
struct SteamMatchMenus::Bindings {
    struct Route {
        std::weak_ptr<SteamConnObject> provider;
        std::weak_ptr<MainMenu> main;
        std::weak_ptr<RankedMenu> ranked;

        bool Notify(GameSessionManager* session,unsigned event,
                    const SteamConnObject::MatchNotice& note) const {
            if (note.kind==1) {
                if (auto menu=main.lock()) return menu->QuickMatchResult(session,int(event));
            } else if (note.kind==2) {
                if (auto menu=ranked.lock())
                    return menu->Status(session,int(event),{note.minimum,note.maximum,note.rating});
            }
            return false;
        }
    };
    struct Current {
        std::shared_ptr<Route> route;
    };
    std::shared_ptr<Current> current=std::make_shared<Current>();
    std::weak_ptr<MainMenu> main;
    std::weak_ptr<RankedMenu> ranked;
    GSMHookSet hooks;
};

SteamMatchMenus::SteamMatchMenus(MainMenuHost& quick,std::weak_ptr<MainMenu> main,
                                 RankedMenuHost& host,std::weak_ptr<RankedMenu> ranked)
    :mBindings(std::make_unique<Bindings>()) {
    mBindings->main=std::move(main);
    mBindings->ranked=std::move(ranked);
    auto owner=[weak=std::weak_ptr<Bindings::Current>(mBindings->current)] {
        auto link=weak.lock();
        auto route=link?std::atomic_load(&link->route):nullptr;
        return route?route->provider.lock():nullptr;
    };
    auto& hooks=mBindings->hooks;
    hooks.Set(quick.quickMatch,[owner](const GSMGameData& game) {
        // 0xc5a257 passes three uninitialized stack words. Use the default
        // request for those fields, without overriding the menu game data.
        if (auto p=owner()) p->StartQuickMatch(game,{});
    });
    hooks.Set(quick.cancelQuickMatch,[owner] {
        if (auto p=owner()) p->StopQuickMatch();
    });
    hooks.Set(host.findGame,[owner](const GSMGameData& game,const RankedRequest& request) {
        auto p=owner();
        return p && p->StartRanked(game,request);
    });
    hooks.Set(host.cancelMatch,[owner] {
        if (auto p=owner()) p->StopRanked();
    });
    hooks.Set(host.adjustRange,[owner](bool increase) {
        if (auto p=owner()) {
            if (increase) p->WidenRange();
            else p->NarrowRange();
        }
    });
}

SteamMatchMenus::~SteamMatchMenus()=default;
GSMLobby::Factories::SteamForLink SteamMatchMenus::Factory(SteamConnObject::Services services) const {
    std::weak_ptr<Bindings::Current> weak=mBindings->current;
    return [weak,main=mBindings->main,ranked=mBindings->ranked,base=std::move(services)](
            std::weak_ptr<GSMConnection> connection) {
        auto link=weak.lock();
        if (!link) return std::make_unique<SteamLobbyProvider>(base,connection);
        auto route=std::make_shared<Bindings::Route>();
        route->main=main;
        route->ranked=ranked;
        auto bound=base;
        bound.match=[weak,address=std::weak_ptr<Bindings::Route>(route),prior=base.match](
                GameSessionManager* session,unsigned event,const SteamConnObject::MatchNotice& notice) {
            auto current=weak.lock();
            auto active=current?std::atomic_load(&current->route):nullptr;
            if (active && active==address.lock() && active->Notify(session,event,notice)) return;
            if (prior) prior(session,event,notice);
        };
        auto provider=std::make_unique<SteamLobbyProvider>(std::move(bound),connection);
        route->provider=provider->Owner();
        std::atomic_store(&link->route,std::move(route));
        return provider;
    };
}
} // namespace Moho
