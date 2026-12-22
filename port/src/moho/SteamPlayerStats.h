#pragma once
#include "SteamProfile.h"
#include <array>
#include <cstddef>

namespace Moho {
class SteamPlayerStats {
public:
    using Id=std::uint64_t;
    enum class Kind { Integer,Float,Average };
    struct Entry {
        const char* name;
        Kind kind;
        int integer=0;
        float number=0,count=0,seconds=0;
    };
    static constexpr unsigned Count=181;
    using Catalog=std::array<Entry,Count>;
    explicit SteamPlayerStats(SteamProfileServices);                          // 0xb058a0
    ~SteamPlayerStats()=default;                                              // 0xb05980
    bool Request();                                                           // 0xb059e0
    bool Store();                                                             // 0xb05ab0
    bool Ready() const { return mReady; }
    const Catalog& Entries() const { return mEntries; }
    SteamProfileCallback& Received() { return mReceived; }
    SteamProfileCallback& Stored() { return mStored; }

    void AddFloat(unsigned index,float);                                      // 0xb05b80
    void AddInteger(unsigned index,int);                                      // 0xb05bc0
    void AddAverage(unsigned index,float count,float seconds);                 // 0xb05bf0
    void SetFloat(unsigned index,float);                                      // 0xb05c50
    void SetInteger(unsigned index,int);                                      // 0xb05c80
    void SetAverage(unsigned index,float);                                    // 0xb05ca0
    float Float(unsigned index) const;                                        // 0xb05ce0, 0xb05d40
    int Integer(unsigned index) const;                                        // 0xb05d10
    void OnReceived(Id game,int result);                                      // 0xb05d70
    void OnStored(Id game,int result);                                        // 0xb05eb0
private:
    SteamProfileServices mHost;
    Id mGame=0;
    bool mReady=false;
    Catalog mEntries;
    SteamProfileCallback mReceived,mStored;
};
} // namespace Moho
