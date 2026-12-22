#include "LeaderboardCatalog.h"
#include "LeaderboardKeys.h"
#include <stdexcept>

namespace Moho {
LeaderboardCatalog::LeaderboardCatalog(LeaderboardService& host,bool enabled,
                                       const LoadMaps& load,const char* language)
    :service(host) {
    RequestAll(enabled,load,language);
}

void LeaderboardCatalog::Clear() {
    // Keep the map request and the cached readiness result between refreshes.
    for (auto& table:tables) {
        for (auto& item:table) item.second.reset();
        table.clear();
    }
}

void LeaderboardCatalog::RequestAll(bool enabled,const LoadMaps& load,const char* language) {
    if (!enabled) return;
    Clear();
    auto group=[&](Table& table,const char* prefix,const auto& keys,unsigned format=1) {
        for (const char* key:keys) {
            const unsigned display=key==board::TotalTime?2:format;
            Add(table,key,LeaderboardInfo(prefix,display,key));
        }
    };

    auto& ranked=tables[0];
    group(ranked,"AssRanked1v1",board::RankedKeys);                             // 0xb06990
    group(ranked,"AssRanked1v1",board::WinKeys);                                // 0xb06ea0
    group(ranked,"AssRanked1v1",board::CounterKeys);                            // 0xb07830

    auto skirmish=[&](Table& table,const char* prefix) {                       // 0xb074f0
        group(table,prefix,board::WinKeys);
        group(table,prefix,board::CounterKeys);
        group(table,prefix,board::ScoreKeys);
        // Both outer callers issue the counter requests a second time.
        // Insertion retains the handle that first occupied each key.
        group(table,prefix,board::CounterKeys);
    };
    skirmish(tables[1],"Ass");
    skirmish(tables[2],"Sup");

    auto& universal=tables[4];
    group(universal,"Uni",board::ScoreKeys);                                    // 0xb081f0
    group(universal,"Uni",board::CounterKeys);
    for (const char* key:board::SharedKeys) {                                 // 0xb08500
        // The three faction play requests reuse the final matchup key.
        // Their searches still happen and the first handle stays in place.
        bool plays=key==board::UEFPlays || key==board::CybranPlays || key==board::IllPlays;
        Add(universal,plays?board::IllvCybran:key,LeaderboardInfo("Uni",2,key));
    }
    for (const char* key:board::ProfileKeys)                                   // 0xb09160
        Add(universal,key,LeaderboardInfo(key));
    if (language) {
        service.customName=board::Locale;
        for (unsigned i=0;i<128 && language[i];++i) service.customName+=language[i];
        const char* key=service.customName.c_str();
        Add(universal,key,LeaderboardInfo(key));
    }
    if (mapsRequested) RequestMaps(load);
}

bool LeaderboardCatalog::Add(Table& table,const char* key,const LeaderboardInfo& info) {
    auto handle=std::make_unique<CLeaderboardHandle>(service);
    handle->Request(info);
    if (table.size()>0x1ffffffd && table.find(key)==table.end())
        throw std::length_error("map/set<T> too long");
    return table.emplace(key,std::move(handle)).second;
}

CLeaderboardHandle* LeaderboardCatalog::Find(const Table& table,const char* key) {
    auto it=table.find(key);
    return it==table.end()?nullptr:it->second.get();
}

bool LeaderboardCatalog::Ready(const Table& table) {
    for (const auto& row:table) if (!row.second->Ready()) return false;
    return true;
}

bool LeaderboardCatalog::RefreshReady() {
    for (const auto& table:tables) if (!Ready(table)) return ready=false;
    return ready=true;
}

void LeaderboardCatalog::RequestMaps(const LoadMaps& load) {
    mapsRequested=true;
    if (!load) return;
    for (const auto& map:load(false,true)) {
        const char* key=map.id.c_str();
        Add(tables.back(),key,LeaderboardInfo("Uni",2,key));
    }
}
} // namespace Moho
