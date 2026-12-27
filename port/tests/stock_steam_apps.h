#pragma once
#include "stock_steam_result.h"
#include <cstdio>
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

#ifdef SC2_PC_AUDIO_SHA256
#include "../src/moho/VerifiedAudioFile.h"
#ifdef SC2_PC_AUDIO_EMBEDDED
#include "../src/moho/StockAudioPackage.h"
const std::filesystem::path& PreviewProfile();
#endif
#endif

namespace stockplay {
// Prefer Steam's existing retail interface. Also accept an installed
// native flat API in the game's bin folder. No app ID override.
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
#ifdef SC2_PC_AUDIO_SHA256
    // Query the local game's 32-bit API in the bundled Win32 process.
    // The working directory lets Steam see the game's own steam_appid.txt
    // without changing this player's profile directory or environment.
    static bool Retail(const std::filesystem::path& bin,Moho::SteamMapPacks& packs) {
#ifdef SC2_PC_AUDIO_EMBEDDED
        Moho::audio::StockAudioPackage bundle(PreviewProfile(),SC2_PC_AUDIO_BYTES,SC2_PC_AUDIO_SHA256);
        std::string error;
        if (!bundle.Open(error)) return false;
        const auto& helper=bundle.Path();
#else
        auto helper=bin/"SC2-StockAudio32.exe";
        Moho::audio::VerifiedAudioFile verified;
        if (!verified.check(helper.c_str(),SC2_PC_AUDIO_BYTES,SC2_PC_AUDIO_SHA256)) return false;
#endif
        STARTUPINFOW start{};
        start.cb=sizeof(start);
        PROCESS_INFORMATION child{};
        std::wstring cmd=L"\""+helper.wstring()+L"\" --installed-packs";
        if (!CreateProcessW(helper.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,
                            nullptr,bin.c_str(),&start,&child)) return false;
        CloseHandle(child.hThread);
        DWORD result=0;
        if (WaitForSingleObject(child.hProcess,8000)==WAIT_OBJECT_0)
            GetExitCodeProcess(child.hProcess,&result);
        else {
            TerminateProcess(child.hProcess,1);
            WaitForSingleObject(child.hProcess,1000);
        }
        CloseHandle(child.hProcess);
        if (stocksteam::Decode(result,packs)) {
            std::puts("Steam DLC checked with the installed PC library");
            return true;
        }
        if (result==stocksteam::NoSteam) std::puts("Steam DLC unavailable. Start Steam before opening the player.");
        else if (result==stocksteam::WrongGame) std::puts("Steam could not confirm the game subscription.");
        else std::puts("Steam DLC could not use the installed Win32 library.");
        return false;
    }
#endif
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
        if (!Moho::SteamMapPacks::FromArchives(data).Available()) return {};
        auto bin=data.parent_path()/"bin";
#ifdef SC2_PC_AUDIO_SHA256
        if (fs::is_regular_file(fs::symlink_status(bin/"steam_api.dll",error))) {
            Moho::SteamMapPacks packs;
            if (Retail(bin,packs)) return packs;
        }
#endif
#ifdef _WIN64
        auto dll=bin/"steam_api64.dll";
#else
        auto dll=bin/"steam_api.dll";
#endif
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
            return subscribed(licenses,app) && installed(licenses,app);
        });
    }
};
} // namespace stockplay
