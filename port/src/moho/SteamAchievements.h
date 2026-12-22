#pragma once
#include "SteamProfile.h"
#include "LuaBinder.h"
#include <array>
#include <string>

namespace Moho {
class SteamAchievements {
public:
    struct Entry {
        const char* key;
        std::string name,description;
        bool achieved=false;
    };
    using Id=std::uint64_t;
    static constexpr unsigned Count=47;
    using Catalog=std::array<Entry,Count>;

    explicit SteamAchievements(SteamProfileServices);                         // 0xb05fa0
    ~SteamAchievements()=default;                                             // 0xb060a0
    bool Ready() const { return mReady; }
    const Catalog& Entries() const { return mEntries; }
    bool Request();                                                           // 0xb06120
    void Set(unsigned index);                                                 // 0xb04090
    void OnReceived(Id,int result);                                           // 0xb061d0
    void OnStored(Id,int result);                                             // 0xb062f0
    void OnAchievementStored(Id);                                             // 0xb06360
    SteamProfileCallback& Received() { return mReceived; }
    SteamProfileCallback& Stored() { return mStored; }
    SteamProfileCallback& AchievementStored() { return mAchievementStored; }
private:
    SteamProfileServices mHost;
    Id mGame=0;
    bool mReady=false;
    Catalog mEntries;
    SteamProfileCallback mReceived,mStored,mAchievementStored;
};

class SteamAchievementBindings {
public:
    using Current=std::function<SteamAchievements*()>;
    SteamAchievementBindings(LuaInitGroups&,Current);
private:
    Current mCurrent;
    CScrLuaBinder mDisplay,mSet,mSave;
};
} // namespace Moho
