#include "GameBrowserSearch.h"
#include "GameBrowser.h"
#include "SteamConnObject.h"
#include <functional>
#include <utility>

namespace Moho {
struct GameBrowserSearch::Binding {
    GameBrowserHost& host;
    SteamConnObject& provider;
    Binding(GameBrowserHost& h,SteamConnObject& p):host(h),provider(p) {}

    // Only restore a slot if it still belongs to a retired binding. Another
    // host hook or a more recent binding must survive this one's removal.
    template<class... A> struct Slot {
        std::weak_ptr<Binding> target;
        void (*invoke)(SteamConnObject&,A...);
        std::function<void(A...)> previous;
        void operator()(A... args) const {
            if (auto active=target.lock()) invoke(active->provider,std::forward<A>(args)...);
            else if (previous) previous(std::forward<A>(args)...);
        }
    };
    template<class... A,class F>
    static void Set(std::function<void(A...)>& slot,const std::shared_ptr<Binding>& owner,F hook) {
        slot=Slot<A...>{owner,hook,std::move(slot)};
    }
    template<class... A> static void Restore(std::function<void(A...)>& slot) {
        while (auto* value=slot.template target<Slot<A...>>()) {
            if (!value->target.expired()) break;
            auto old=std::move(value->previous);
            slot=std::move(old);
        }
    }
    ~Binding() {
        Restore(host.stopFind);
        Restore(host.beginFind);
        Restore(host.addQuery);
        Restore(host.clearQuery);
    }
};

GameBrowserSearch::~GameBrowserSearch() { Unbind(); }
void GameBrowserSearch::Unbind() { mActive.reset(); }
void GameBrowserSearch::Bind(GameBrowserHost& host) {
    Unbind();
    auto owner=std::make_shared<Binding>(host,mProvider);
    Binding::Set(host.clearQuery,owner,[](SteamConnObject& p) { p.ClearQuery(); });
    Binding::Set(host.addQuery,owner,[](SteamConnObject& p,const std::string& s) { p.AddQuery(s); });
    Binding::Set(host.beginFind,owner,[](SteamConnObject& p,GameBrowserData& data,int kind,
                                        unsigned distance,bool password,bool dlc) {
        p.BeginFind(data.Receiver(kind==1),kind,distance,password,dlc);
    });
    Binding::Set(host.stopFind,owner,[](SteamConnObject& p) { p.StopFind(); });
    mActive=std::move(owner);
}
} // namespace Moho
