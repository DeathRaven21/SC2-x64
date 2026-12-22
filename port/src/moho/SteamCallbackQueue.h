#pragma once
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>

namespace Moho {
class SteamCallbackQueue {
public:
    using Work=std::function<void()>;
    void Post(Work);                                                          // 0xafe470
    void Dispatch();                                                          // 0xafe380
    bool Empty() const;
    std::size_t Count() const;
    static void CheckPush(std::size_t count,unsigned first);
private:
    mutable std::recursive_mutex mMutex;
    std::deque<Work> mQueue;
    unsigned mFirst=0;
};

// The lobby callback records carry values. They can outlive the provider
// that supplied the handlers while waiting for the application thread.
class SteamLobbyEvents {
public:
    using Id=std::uint64_t;
    struct Handlers {
        std::function<void(Id,Id)> inviteAccepted;                            // 0xafe5a0
        std::function<void(Id)> launchedFromInvite;                           // 0xafe5d0
        std::function<void(Id,bool)> lobbyEntered;                            // 0xafe500
        std::function<void(Id,unsigned)> lobbyCreated;                         // 0xafe530
    };
    explicit SteamLobbyEvents(SteamCallbackQueue& queue):mQueue(queue) {}
    SteamLobbyEvents(const SteamLobbyEvents&)=delete;
    SteamLobbyEvents& operator=(const SteamLobbyEvents&)=delete;
    Handlers& Callbacks() { return *mCallbacks; }
    void LaunchedFromInvite(Id lobby);                                         // 0xb000f0
    void OnInviteAccepted(Id lobby,Id sender);                                 // 0xb00140
    void OnLobbyEntered(Id lobby,unsigned response,bool ioFailure);            // 0xb001a0
    void OnLobbyCreated(Id lobby,unsigned result,bool ioFailure);              // 0xb027a0
private:
    template<class F,class... Args>
    void Post(F Handlers::* member,Args... args) {
        std::weak_ptr<Handlers> weak=mCallbacks;
        mQueue.Post([weak,member,args...] {
            if (auto current=weak.lock()) {
                auto& handler=current.get()->*member;
                if (handler) handler(args...);
            }
        });
    }
    SteamCallbackQueue& mQueue;
    std::shared_ptr<Handlers> mCallbacks=std::make_shared<Handlers>();
};
} // namespace Moho
