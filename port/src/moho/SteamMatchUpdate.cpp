#include "SteamMatchUpdate.h"
#include "SteamPlayerStats.h"
#include "gpg/Log.h"
#include "gpg/Time.h"

namespace Moho {
struct SteamConnObject::Driver {
    SteamConnObject& owner;
    std::unique_lock<std::recursive_mutex>& lock;
    LobbyState& state=owner.mLobby;
    const Services& services=owner.mServices;

    void Offer() {
        state.Offer(services,owner.mCallbacks,owner.Player(),owner.mPending);
    }
    void QuickFailure() {
        gpg::LOG_Printf("Unable to create a quickmatch lobby");
    }
    void Notify(unsigned event,bool session) {
        auto status=state;
        lock.unlock();
        auto notify=[&](GameSessionManager* manager) { status.Notify(services,owner.Player(),manager,event); };
        if (session && services.withManager) services.withManager(notify);
        else notify(nullptr);
        lock.lock();
    }
    bool Republish() {
        GSMGameData game;
        lock.unlock();
        const bool ok=services.readGame && services.readGame(game);
        if (ok) owner.Publish(game);
        lock.lock();
        return ok;
    }
    bool Search() {
        auto& finder=owner.mGames;
        lock.unlock();
        finder.ClearResults();
        finder.SetFound([p=&owner](const GSMGameData&) { p->Acknowledge(); });
        finder.SetDone([p=&owner](bool) { p->CompleteFind(); });
        lock.lock();
        if (state.progress!=7) return true;
        auto* stats=services.playerStats?services.playerStats():nullptr;
        const bool ranked=state.kind==2 && owner.mPending.mUnknown1A5;
        state.rating=LobbyState::Rank(stats?stats->Float(ranked?101:178):0.0f);
        auto* metadata=state.kind==2?nullptr:&PatchableMetadata::Get();
        return matching::Filters(state,owner.mPending,metadata,finder);
    }
    void Select() {
        lock.unlock();
        owner.SelectMatch();
        lock.lock();
    }
    void Release() {
        owner.mRetainProgress=true;
        lock.unlock();
        if (services.releaseLobbyHost) services.releaseLobbyHost();
        lock.lock();
    }
    void Released() { owner.mRetainProgress=false; }
    void Join() {
        auto status=state;
        auto game=owner.mGame;
        lock.unlock();
        status.TryJoin(services,owner.Player(),game);
        lock.lock();
        if (state.progress==14 && state.kind==status.kind) {
            state.progress=status.progress;
            state.action=status.action;
        }
    }
    float Elapsed() const {
        if (!services.ticks) return float(gpg::time::Timer{owner.mCreatedAt}.ElapsedSeconds());
        const auto ticks=std::int64_t(std::uint64_t(services.ticks())-std::uint64_t(owner.mCreatedAt));
        return float(double(ticks)*double(gpg::time::gSecondsPerTick));
    }
    std::optional<unsigned> Rounds() const {
        return services.currentRounds?services.currentRounds():std::optional<unsigned>{};
    }
    void Record(unsigned rounds) const {
        if (auto* stats=services.playerStats?services.playerStats():nullptr) stats->SetInteger(0xb1,int(rounds));
    }
};

void SteamConnObject::Update(float seconds) {
    std::unique_lock lock(mMutex);
    Driver driver{*this,lock};
    matching::Advance(mLobby,seconds,driver);
}
void SteamConnObject::RunCallbacks() const {
    if (mServices.games.runCallbacks) mServices.games.runCallbacks();
}
} // namespace Moho
