#include "GSMCallbacks.h"
#include "GSMConnectionAdapter.h"
#include "GSMUpdate.h"
#include "GSMScoreServices.h"
#include "GameSessionManager.h"
#include "MainMenu.h"
#include "UserFrameServices.h"
#include "WldClientEvents.h"
#include "WldSessionUI.h"
#include "gpg/Log.h"
#include <stdexcept>
#include <utility>

namespace Moho {
// Each original registration replaces a single slot. The PC removal routines
// only remove a matching callback. Preserve that rule for the host slots and
// restore any prior hook when an installation ends.
struct GSMCallbacks::Wiring {
    struct Token {};
    std::shared_ptr<Token> active=std::make_shared<Token>();
    std::vector<std::function<void()>> cleanup;

    template<class... A> struct Slot {
        std::weak_ptr<Token> token;
        std::function<void(A...)> handler,previous;
        void operator()(A... args) const {
            // A handler may unbind itself during the call.
            auto fn=token.expired()?previous:handler;
            if (fn) fn(std::forward<A>(args)...);
        }
    };
    template<class... A,class F> void Set(std::function<void(A...)>& dst,F fn) {
        using Entry=Slot<A...>;
        cleanup.emplace_back([&dst] {
            while (auto* p=dst.template target<Entry>()) {
                if (!p->token.expired()) break;
                auto previous=std::move(p->previous);
                dst=std::move(previous);
            }
        });
        dst=Entry{active,std::move(fn),std::move(dst)};
    }
    ~Wiring() {
        active.reset();
        for (auto i=cleanup.rbegin();i!=cleanup.rend();++i) (*i)();
    }
};

GSMCallbacks::GSMCallbacks(std::shared_ptr<GSMConnection> link):mLink(std::move(link)) {
    if (!mLink) throw std::invalid_argument("missing lobby connection");
}

GSMCallbacks::~GSMCallbacks() {
    UnbindWorld();
    UnbindMenu();
}

void GSMCallbacks::BindMenu(MainMenu& menu,MainMenuHost& host,GSMUpdateServices& services) {
    std::lock_guard lock(mLink->mMutex);
    UnbindMenu();
    mMenu=std::make_unique<Wiring>();
    mMenu->Set(host.joinRequests,[this,&menu,&services](bool active) {        // 0xaf0460, 0xaf04a0
        std::lock_guard lock(mLink->mMutex);
        mJoinRequests.reset();
        if (!active) return;
        mJoinRequests=std::make_unique<Wiring>();
        mJoinRequests->Set(services.invitationStarted,[&menu] { menu.JoinStarted(); });
    });
    mMenu->Set(host.joinResults,[this,&menu](bool active) {                   // 0xaf04f0, 0xaf0530
        std::lock_guard lock(mLink->mMutex);
        mJoinResults.reset();
        if (!active) return;
        mJoinResults=std::make_unique<Wiring>();
        mJoinResults->Set(mLink->Adapter().hooks.joinResult,
            [&menu](bool success,unsigned reason,GameSessionManager* manager) {
                menu.JoinResult(success,reason,manager);
            });
    });
    mMenu->Set(host.acceptRequests,[this](bool active) {                      // 0xaf0610
        std::lock_guard lock(mLink->mMutex);
        mAcceptRequests=active;
    });
    mMenu->Set(services.pendingPlayer,[this](unsigned id) { PendingPlayer(id); });
}

void GSMCallbacks::UnbindMenu() {
    std::lock_guard lock(mLink->mMutex);
    mAcceptRequests=false;
    mJoinResults.reset();
    mJoinRequests.reset();
    mMenu.reset();
}

void GSMCallbacks::BindWorld(CWldUiInterface& client,UserFrameServices& frames,WldSessionUI& ui) {
    UnbindWorld();
    mWorld=std::make_unique<Wiring>();
    mWorld->Set(client.Hooks().payload,[this](unsigned id,const PayloadData& data) {
        Payload(id,data);
    });
    mWorld->Set(frames.desync,[this](int tick,const Names& names) { Desync(tick,names); });
    mWorld->Set(frames.requestStart,[this](const GSMBet& request) {             // 0xa8a026
        std::lock_guard lock(mLink->mMutex);
        if (auto* manager=mLink->mCurrent) manager->DefaultHook70(request);
    });
    mWorld->Set(frames.requestEnd,[this](const GSMBet& request) {               // 0xa8a065
        std::lock_guard lock(mLink->mMutex);
        if (auto* manager=mLink->mCurrent) manager->DefaultHook74(request);
    });
    mWorld->Set(ui.showTimeout,[this] { DisconnectDetected(); });
    mWorld->Set(ui.hideTimeout,[this] { DisconnectCleared(); });
}

void GSMCallbacks::BindScores(UserFrameServices& frames,std::shared_ptr<const GSMScoreServices> scores) {
    if (!scores) return;
    if (!mWorld) mWorld=std::make_unique<Wiring>();
    mWorld->Set(frames.endManager,[this] { mLink->NotifyGameEnded(); });
    mWorld->Set(frames.eliminated,[this,scores](ArmyScoreTable table) {
        mLink->Eliminated(std::move(table),*scores);
    });
    mWorld->Set(frames.victory,[this,scores](ArmyScoreTable table) {
        mLink->Victory(std::move(table),*scores);
    });
}

void GSMCallbacks::UnbindWorld() { mWorld.reset(); }

bool GSMCallbacks::NoConnector() const {
    std::lock_guard lock(mLink->mMutex);
    return mLink->mConnector.expired();
}

bool GSMCallbacks::CanAcceptRequest() const {
    std::lock_guard lock(mLink->mMutex);
    return mAcceptRequests && mLink->mPhase==0 && mLink->mConnector.expired();
}

void GSMCallbacks::HostResult(bool success,unsigned reason) const {
    std::lock_guard lock(mLink->mMutex);
    if (auto* manager=mLink->mCurrent) manager->NotifyHost(success,reason);
}

void GSMCallbacks::PendingPlayer(unsigned id) const {
    std::lock_guard lock(mLink->mMutex);
    if (auto* manager=mLink->mCurrent) {
        if (auto callback=handlers.pendingPlayer) callback(*manager,id);
        else manager->PendingPlayer(id);
    }
}

void GSMCallbacks::Payload(unsigned id,const PayloadData& data) const {
    std::lock_guard lock(mLink->mMutex);
    if (auto* manager=mLink->mCurrent) {
        if (auto callback=handlers.payload) callback(*manager,id,data);
        else manager->Payload(id,data);
    }
}

void GSMCallbacks::Desync(int tick,const Names& names) const {
    std::lock_guard lock(mLink->mMutex);
    if (auto* manager=mLink->mCurrent) {
        if (auto callback=handlers.desync) callback(*manager,tick,names);
        else manager->Desync(tick,names);
    }
}

void GSMCallbacks::Disconnect(const Notice& handler,void (GameSessionManager::*fallback)()) const {
    std::lock_guard lock(mLink->mMutex);
    if (auto* manager=mLink->mCurrent) {
        if (auto callback=handler) callback(*manager);
        else (manager->*fallback)();
    }
}

void GSMCallbacks::DisconnectDetected() const { Disconnect(handlers.detected,&GameSessionManager::DisconnectDetected); }
void GSMCallbacks::DisconnectCleared() const { Disconnect(handlers.cleared,&GameSessionManager::DisconnectCleared); }
void GSMCallbacks::DisconnectDismissed() const { Disconnect(handlers.dismissed,&GameSessionManager::DisconnectDismissed); }
void GSMCallbacks::DisconnectQuit() const { Disconnect(handlers.quit,&GameSessionManager::DisconnectQuit); }

} // namespace Moho

namespace {
void BaseNotice(const char* name) {
    gpg::LOG_Printf("GameSessionManager::%s called. You should implement this function in your child class.",name);
}
}

void GameSessionManager::DisconnectDetected() { BaseNotice("DisconnectDetected"); }
void GameSessionManager::DisconnectCleared() { BaseNotice("DisconnectCleared"); }
void GameSessionManager::DisconnectDismissed() { BaseNotice("DisconnectDismissed"); }
void GameSessionManager::DisconnectQuit() { BaseNotice("DisconnectQuit"); }
