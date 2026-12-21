#include "SavedGameLaunch.h"
#include "LuaTransfer.h"
#include <stdexcept>
#include <utility>
extern "C" {
#include <lua.h>
}

namespace Moho {
SavedGameLaunch PrepareSavedGameLaunch(SavedGameReader& reader,lua_State* userState) {
    if (!reader.mArchive) throw std::logic_error("saved game not open");
    auto& h=reader.mHeader;
    // Negative focus selects the first name but remains negative on the launch.
    auto index=h.mFocusArmy<0 ? 0u:unsigned(h.mFocusArmy);
    if (index>=h.mArmies.size()) throw std::runtime_error("invalid saved game focus army");

    auto session=reader.ReadSession();
    if (!session) throw std::runtime_error("missing saved game session");
    SavedGameLaunch result;
    if (session->mVersion2) result.mManager=reader.ReadManager();               // 0xa7a0de

    auto info=std::make_shared<LaunchInfoLoad>();
    info->mUnknownA0=std::move(session);
    auto* name=h.mArmies[index].mName.c_str();
    info->mCommandSources.push_back({0,name,~0u});                             // 0xa7a3e0
    info->mArmies.resize(h.mArmies.size());
    for (auto& army:info->mArmies) army.mCommandSources.Add(0);
    info->mUnknown68=h.mFocusArmy;
    info->mOriginal=std::dynamic_pointer_cast<LaunchInfoNew>(h.mLaunch);
    if (info->mOriginal) {
        info->mScenarioMods=info->mOriginal->mScenarioMods;
        if (!info->mScenarioMods.empty()) {
            if (!userState) throw std::logic_error("missing user state for scenario mods");
            auto mods=LuaDecode(info->mScenarioMods,userState);
            if (!mods.Push()) throw std::runtime_error("invalid saved game mods");
            lua_setglobal(userState,"__active_mods");
        }
    }
    info->mScenarioInfo=h.mScenarioInfo;
    result.mName=h.mSessionName;
    result.mClients=CreateClientManager(1,0,true);
    result.mClients->AddLocal(name,0,0,0);
    info->mArchive=std::move(reader.mArchive);
    result.mInfo=std::move(info);
    return result;
}
} // namespace Moho
