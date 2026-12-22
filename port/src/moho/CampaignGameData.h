#pragma once
#include "CampaignMenu.h"

namespace Moho::campaign {
inline bool Current(const CampaignHost& host) {
    return host.session && (!host.currentSession || host.currentSession(host.session));
}

// Menu launch and summary continuation both preserve unrelated session settings.
bool PrepareGame(CampaignHost&,GSMGameData&,const std::string& operation,int difficulty,bool skipNIS);
} // namespace Moho::campaign
