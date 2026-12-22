#pragma once
#include "GameFinder.h"

namespace Moho {
class FriendFinder final : public AsyncThreadedNetworkCall {
public:
    using Id=GameFinder::Id;
    using Found=GameFinder::Found;
    struct Session { Id game=0,lobby=0; };
    struct Services {
        AsyncThreadedNetworkCall::Services worker;
        std::function<void()> runCallbacks;
        std::function<unsigned(unsigned)> friendCount;
        std::function<Id()> localUser;
        std::function<Id(unsigned,unsigned)> friendByIndex;
        std::function<bool(Id,Session&)> gamePlayed;
        std::function<std::string(Id)> persona;
        std::function<std::string(Id,const char*)> data;
        std::function<void(Id)> requestData;
    };
    explicit FriendFinder(Services);                                          // 0xafa960
    ~FriendFinder() override;                                                 // 0xafb980
    void Search();                                                            // 0xafb4a0
    void ClearResults();                                                      // 0xafb420
    void SetFound(Found);                                                     // 0xafb5e0
    bool Find(Id key,Id& out) const;                                          // 0xafb650
    unsigned Listed() const;
    unsigned Index() const;
private:
    void NameThread() override;                                               // 0xafaa10
    void Execute() override;                                                  // 0xafaac0
    void Poll() override;                                                     // 0xafab10
    void Cancelled() override;                                                // 0xafb330
    void Replay();                                                            // 0xafb520
    void AddLobby(std::string name,Id lobby);                                 // 0xafadd0
    void ResetResults();                                                      // 0xafaa20
    void StartRequest();                                                      // 0xafb3b0
    Services mProvider;
    bool mInitialized=false;
    unsigned mListed=0,mIndex=0,mCount=0;
    std::list<GSMGameData> mGames;
    Found mFound;
    std::set<Id> mKnown;
};
} // namespace Moho
