#pragma once
#include "LeaderboardHandle.h"
#include "SkirmishSetup.h"
#include <array>
#include <map>
#include <memory>
#include <vector>

namespace Moho {
// Keys are addresses of catalog strings, including short strings stored
// inside a map record. Two records with the same text remain distinct.
class LeaderboardCatalog {
public:
    using Table=std::map<const char*,std::unique_ptr<CLeaderboardHandle>>;
    using LoadMaps=std::function<const std::vector<SkirmishSetup::Map>&(bool,bool)>;
    explicit LeaderboardCatalog(LeaderboardService& provider) : service(provider) {}

    LeaderboardCatalog(LeaderboardService&,bool enabled,const LoadMaps&,const char* language);
    void Clear();                                                             // 0xb06660
    void RequestAll(bool enabled,const LoadMaps& load={},const char* language=nullptr); // 0xb09800
    bool Add(Table&,const char* key,const LeaderboardInfo&);                  // 0xb0c460
    static CLeaderboardHandle* Find(const Table&,const char* key);             // 0xb0c550
    static bool Ready(const Table&);                                          // 0xb0ab10
    bool RefreshReady();                                                      // 0xb0ab50
    void RequestMaps(const LoadMaps&);                                        // 0xb08fd0

    std::array<Table,5> tables;
    bool ready=false,mapsRequested=false;
private:
    LeaderboardService& service;
};
} // namespace Moho
