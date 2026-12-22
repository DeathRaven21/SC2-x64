#pragma once
#include "AsyncThreadedNetworkCall.h"
#include "GSMGameData.h"
#include <cstdint>
#include <list>
#include <map>
#include <set>
#include <vector>

namespace Moho {
bool IsValidSteamId(std::uint64_t id);                                        // 0xaf8ea0

// Matchmaking uses asynchronous list results and separate metadata updates.
// The provider owns these registrations for the lifetime of the finder.
class GameFinder final : public AsyncThreadedNetworkCall {
public:
    using Id=std::uint64_t;
    using Found=std::function<void(const GSMGameData&)>;
    using Done=std::function<void(bool)>;
    struct Services {
        AsyncThreadedNetworkCall::Services worker;
        std::function<void(GameFinder&,bool)> watchData;
        std::function<void(GameFinder&,Id,bool)> watchList;
        std::function<void(const std::string&,const std::string&,int)> stringFilter;
        std::function<void(const std::string&,int,int)> numericFilter;
        std::function<void(const std::string&,int)> nearFilter;
        std::function<void(unsigned)> resultLimit;
        std::function<void(unsigned)> distance;
        std::function<Id()> localUser;
        std::function<bool()> allowMultiplayer;
        std::function<bool()> findMismatchedBuilds;
        std::function<Id()> request;
        std::function<void()> runCallbacks;
        std::function<Id(unsigned)> at;
        std::function<std::string(Id,const char*)> data;
        std::function<void(Id)> requestData;
    };
    explicit GameFinder(Services);                                            // 0xaf8f50
    ~GameFinder() override;                                                   // 0xafb830, 0xaf9070
    void Search(unsigned flags,unsigned distance);                             // 0xaf9f30
    void ClearResults();                                                      // 0xaf9eb0
    std::vector<std::string> Terms() const;
    void ClearFilters();                                                      // 0xafa120
    void SetTerms(std::vector<std::string> terms);                             // 0xafa080
    void StringFilter(std::string key,std::string value);                      // 0xafa1d0
    void NumericFilter(std::string key,int value,int comparison);              // 0xafa3a0
    void NearFilter(std::string key,int value);                               // 0xafa4c0
    void SetFound(Found);                                                     // 0xafa5d0
    void SetDone(Done);                                                       // 0xafa640
    bool Find(Id key,Id& out) const;                                          // 0xafa680
    void ListResult(Id request,unsigned count,bool failed);                    // 0xafc320
    void ListResult(unsigned count);                                          // 0xafc300
    void DataUpdate(Id lobby,Id member);                                      // 0xafa7c0
    static std::list<GSMGameData>::iterator EraseListing(std::list<GSMGameData>&,
                                                         std::list<GSMGameData>::iterator);
    unsigned Listed() const;
    unsigned Pending() const;
    Id CurrentRequest() const;

    struct Filter {
        enum Kind { String, Numeric, Near } kind;
        std::string text;
        int number=0,comparison=0;
    };
    using Filters=std::map<std::string,Filter>;
    using KnownLobbies=std::set<Id>;
private:
    friend class SteamConnObject;
    void NameThread() override;                                               // 0xaf90f0
    void StartRequest();                                                      // 0xaf9e40
    void Execute() override;                                                  // 0xaf91a0
    void Poll() override;                                                     // 0xaf9500
    void Cancelled() override;                                                // 0xaf9d10
    void Completed() override;                                                // 0xaf9dc0
    void ResetResults();                                                      // 0xaf9100
    void SetRequest(Id);
    void AcceptCount(unsigned count,bool failed);                             // 0xaf9470
    void AddLobby(Id lobby);                                                  // 0xaf96c0
    void Replay();                                                            // 0xaf9fc0
    Services mProvider;
    bool mReceived=false;
    unsigned mFlags=0,mDistance=0;
    std::vector<std::string> mTerms;
    Filters mFilters;
    unsigned mListed=0,mPending=0;
    std::list<GSMGameData> mGames;
    unsigned mTotal=0;
    Found mFound;
    Done mDone;
    KnownLobbies mKnown;
    Id mRequest=0;
};
} // namespace Moho
