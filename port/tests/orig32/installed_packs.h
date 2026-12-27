#pragma once
// Local ownership query for the game's Win32 Steamworks redistributable.
// This mode never starts an audio session or loads the original game.
#include "../../src/moho/VerifiedAudioFile.h"
#include "../stock_steam_result.h"
#include <filesystem>
#include <cstring>

namespace stocksteam {
namespace {
template<class F> F Symbol(HMODULE dll,const char* name) {
    auto p=GetProcAddress(dll,name);
    F fn=nullptr;
    static_assert(sizeof p==sizeof fn);
    std::memcpy(&fn,&p,sizeof fn);
    return fn;
}

// Retail SteamApps003 and SteamUtils005 predate the exported flat API.
// Restrict the ABI to the exact library shipped with this PC build.
struct Apps003 {
    virtual bool IsSubscribed()=0;
    virtual bool IsLowViolence()=0;
    virtual bool IsCybercafe()=0;
    virtual bool IsVACBanned()=0;
    virtual const char* CurrentGameLanguage()=0;
    virtual const char* AvailableGameLanguages()=0;
    virtual bool IsSubscribedApp(std::uint32_t)=0;
    virtual bool IsDlcInstalled(std::uint32_t)=0;
};
struct Utils005 {
    virtual unsigned SecondsSinceAppActive()=0;
    virtual unsigned SecondsSinceComputerActive()=0;
    virtual int ConnectedUniverse()=0;
    virtual std::uint32_t ServerRealTime()=0;
    virtual const char* IPCountry()=0;
    virtual bool ImageSize(int,unsigned*,unsigned*)=0;
    virtual bool ImageRGBA(int,unsigned char*,int)=0;
    virtual bool CSERIPPort(std::uint32_t*,std::uint16_t*)=0;
    virtual std::uint8_t CurrentBatteryPower()=0;
    virtual std::uint32_t GetAppID()=0;
};

inline int QueryRetailPacks() {
    static_assert(sizeof(void*)==4);
    namespace fs=std::filesystem;
    std::error_code ec;
    auto bin=fs::current_path(ec);
    if (ec || !bin.is_absolute()) return BadLibrary;
    auto path=bin/"steam_api.dll";
    Moho::audio::VerifiedAudioFile verified;
    if (!verified.check(path.c_str(),121984,
        "59ed854645eaa237463eb22f3c5a25f726d7cb2f29440f00a1ec0a4d73d0207a")) return BadLibrary;
    HMODULE dll=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return BadLibrary;
    auto init=Symbol<bool (*)()>(dll,"SteamAPI_Init");
    auto shutdown=Symbol<void (*)()>(dll,"SteamAPI_Shutdown");
    auto apps=Symbol<Apps003* (*)()>(dll,"SteamApps");
    auto utils=Symbol<Utils005* (*)()>(dll,"SteamUtils");
    int result=NoSteam;
    if (init && shutdown && apps && utils && init()) {
        auto* context=utils();
        auto* licenses=apps();
        result=WrongGame;
        if (context && context->GetAppID()==40100 && licenses && licenses->IsSubscribed()) {
            // 0xaff7e0 (main menu) and 0xac16f0 (map catalog) use
            // IsSubscribedApp. Require the installed content too.
            auto packs=Moho::SteamMapPacks::Query([&](std::uint32_t id) {
                return licenses->IsSubscribedApp(id) && licenses->IsDlcInstalled(id);
            });
            result=Encode(packs);
        }
        shutdown();
    }
    FreeLibrary(dll);
    return result;
}
} // namespace
} // namespace stocksteam
