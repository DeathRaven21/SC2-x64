#include "LeaderboardCatalog.h"
#include <stdexcept>

namespace Moho {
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
