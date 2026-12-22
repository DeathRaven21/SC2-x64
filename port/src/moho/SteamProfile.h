#pragma once
#include <atomic>
#include <cstdint>
#include <functional>

namespace Moho {
// A result belongs to one outstanding request. Stored notifications stay
// registered for the lifetime of the profile object. Providers stop delivery
// when Watch is called with active=false.
class SteamProfileCallback {
public:
    using Request=std::uint64_t;
    enum Event : unsigned { Received=1101,Stored=1102,AchievementStored=1103 };
    using Watch=std::function<void(SteamProfileCallback&,Request,bool active)>;
    using Handler=std::function<void(const void*,bool)>;
    SteamProfileCallback(Event,Watch,Handler);
    ~SteamProfileCallback();
    SteamProfileCallback(const SteamProfileCallback&)=delete;
    SteamProfileCallback& operator=(const SteamProfileCallback&)=delete;
    unsigned Id() const { return mEvent; }
    unsigned Size() const;
    Request Pending() const { return mRequest.load(); }
    void Set(Request);
    void Register();
    void Run(const void*);
    void Run(const void*,bool failed,Request);
private:
    Event mEvent;
    Watch mWatch;
    Handler mHandler;
    bool mRegistered=false;
    std::atomic<Request> mRequest{0};
};

struct SteamStatsResult {
    explicit SteamStatsResult(const void* payload);
    std::uint64_t game=0;
    int result=0;
};

struct SteamProfileServices {
    using Id=std::uint64_t;
    SteamProfileCallback::Watch watch;
    std::function<unsigned()> appId;
    std::function<bool()> enabled,hasStats,hasUser,loggedOn;
    std::function<Id()> currentUser;
    std::function<Id(Id)> request;
    std::function<bool(const char*,int&)> readInteger;
    std::function<bool(const char*,float&)> readFloat;
    std::function<bool(const char*,int)> writeInteger;
    std::function<bool(const char*,float)> writeFloat;
    std::function<bool(const char*,float,double)> updateAverage;
    std::function<bool()> store;
    std::function<bool(const char*,bool&)> readAchievement;
    std::function<const char*(const char*,const char*)> attribute;
    std::function<bool(const char*)> setAchievement;

    bool CanRequest(bool checkEnabled=true) const;
};
} // namespace Moho
