#pragma once
#include "../src/moho/SteamMapPacks.h"
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <system_error>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace stockplay {
// Optional native Steamworks flat API. The supplied PC game has an x86
// library. Only an installed x64 redistributable in the game's bin folder
// can serve this process. Do not search the profile or change the app ID.
class SteamAppsSession {
    using Interface=void* (*)();
    using AppID=std::uint32_t (*)(void*);
    using Check=bool (*)(void*,std::uint32_t);
    using Shutdown=void (*)();
    HMODULE module=nullptr;
    Shutdown shutdown=nullptr;

    template<class F> F Function(const char* name) const {
        auto address=GetProcAddress(module,name);
        F fn=nullptr;
        static_assert(sizeof fn==sizeof address);
        std::memcpy(&fn,&address,sizeof fn);
        return fn;
    }
public:
    SteamAppsSession()=default;
    SteamAppsSession(const SteamAppsSession&)=delete;
    SteamAppsSession& operator=(const SteamAppsSession&)=delete;
    ~SteamAppsSession() {
        if (shutdown) shutdown();
        if (module) FreeLibrary(module);
    }
    Moho::SteamMapPacks Open(const std::filesystem::path& data) {
        namespace fs=std::filesystem;
        if (module || !data.is_absolute()) return {};
        std::error_code error;
        for (auto name:{"z_lua_dlc1.scd","z_dlc1.scd","z_dlc1_map_shared.scd"})
            if (!fs::is_regular_file(fs::symlink_status(data/name,error))) return {};
        auto dll=data.parent_path()/"bin"/"steam_api64.dll";
        if (!fs::is_regular_file(fs::symlink_status(dll,error))) return {};
        module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module) return {};

        auto initFlat=Function<int (*)(char*)>("SteamAPI_InitFlat");
        auto init=Function<bool (*)()>("SteamAPI_Init");
        auto close=Function<Shutdown>("SteamAPI_Shutdown");
        auto apps=Function<Interface>("SteamAPI_SteamApps_v008");
        auto utils=Function<Interface>("SteamAPI_SteamUtils_v010");
        auto id=Function<AppID>("SteamAPI_ISteamUtils_GetAppID");
        auto subscribed=Function<Check>("SteamAPI_ISteamApps_BIsSubscribedApp");
        auto installed=Function<Check>("SteamAPI_ISteamApps_BIsDlcInstalled");
        if (!close || !apps || !utils || !id || !subscribed || !installed) return {};
        if (initFlat ? initFlat(nullptr)!=0 : !init || !init()) return {};
        shutdown=close;
        auto* context=utils();
        if (!context || id(context)!=40100) return {};
        auto* licenses=apps();
        if (!licenses || !subscribed(licenses,40100)) return {};
        return Moho::SteamMapPacks::Query([&](std::uint32_t app) {
            return installed(licenses,app);
        });
    }
};
} // namespace stockplay
