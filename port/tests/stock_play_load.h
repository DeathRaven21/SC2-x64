#pragma once
#include "../src/moho/LocalSaveMenus.h"
#include "../src/moho/LocalReplay.h"
#include "../src/moho/LocalSaveSlots.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/GSMSessionDetail.h"
#include "../src/moho/ScenarioInfo.h"
#include "../src/moho/SteamMapPacks.h"
#include "../src/moho/UIDialog.h"
#include "stock_play_window.h"
#include "stock_save_session.h"
#include "stock_replay_session.h"

namespace stockplay {
// Check the launch before closing the list or tearing down an active match.
// A base map can use DLC rules. Conversely, changing a file extension must
// not make its original mod selection or its map's required pack disappear.
struct SkirmishFileCheck {
    static bool Accept(const Moho::LaunchInfoNew& launch,bool dlc,const Moho::SteamMapPacks& packs,
                       const Moho::LaunchInfoLoad* saved=nullptr) {
        using namespace Moho;
        try {
            if ((dlc && !packs.Available()) || !LocalSaveSlots::MatchesMods(launch.mScenarioMods,dlc))
                return false;
            bool ai=false;
            const auto match=stockreplay::detail::Describe(launch,ai);
            const auto base=match.Base();
            const auto terrain=base+".scmap";
            if (!STIMap::HasTerrain(terrain.c_str())) return false;
            // Describe checked the ID and canonical terrain path. Use only
            // the mounted scenario for pack ownership and available starts.
            ScriptState scratch;
            auto* L=scratch.Get();
            RegisterDoScript(L);
            auto scenario=ReadScenarioInfo(L,base+"_scenario.lua");
            auto sameMap=[&](const LuaObject& info) {
                return stockreplay::detail::Upper(stocksave::detail::Field(info,"map"))==
                       stockreplay::detail::Upper(terrain);
            };
            if (!LuaIsTable(scenario) || stocksave::detail::Field(scenario,"type")!="skirmish" ||
                !sameMap(scenario) || (saved && !sameMap(LuaDecode(saved->mScenarioInfo,L)))) return false;
            auto value=LuaRawField(scenario,"mappack");
            const int pack=LuaIsNil(value)?0:stockreplay::detail::Number(scenario,"mappack");
            if (!packs.Contains(pack) || (pack>=4 && !dlc)) return false;
            std::vector<std::string> starts;
            if (!gsm::launch::GetArmyNames(scenario,starts)) return false;
            for (const auto& side:match.sides)
                if (std::find(starts.begin(),starts.end(),side.army)==starts.end()) return false;
            return true;
        } catch (const std::exception&) { return false; }
    }

    static std::unique_ptr<Moho::SavedGameLaunch> Read(const std::string& name,bool dlc,
                                                      const Moho::SteamMapPacks& packs) {
        auto saved=stocksave::ReadSkirmish(name);
        if (!saved || !saved->mInfo || !saved->mInfo->mOriginal ||
            !Accept(*saved->mInfo->mOriginal,dlc,packs,saved->mInfo.get())) return {};
        return saved;
    }
};

// Title selections leave the menu through the outer launch loop. The
// scene stack owns input, hover, list scrolling and all modal dialogs.
struct MenuLoad {
    LocalSaveMenus panel;
    Moho::SteamMapPacks packs;
    std::string file;
    std::unique_ptr<LocalReplay> replay;
    std::unique_ptr<SavedGameLaunch> prepared;

    MenuLoad(ui::SceneRuntime& ui,lua_State* L,SessionLaunchQueue& queue,UIDialog& dialog,
             Moho::SteamMapPacks installed={})
        :panel(ui,L,queue,&dialog),packs(installed) {
        panel.SetSkirmishReader([this](const std::string& name) {
            return PrepareSkirmish(name,panel.DLC());
        });
        panel.SetCampaignReader([this](const std::string& name) {
            prepared=stocksave::Session::ReadCampaign(name);
            return bool(prepared);
        });
    }

    bool PrepareSkirmish(const std::string& name,bool dlc) {
        prepared=SkirmishFileCheck::Read(name,dlc,packs);
        return bool(prepared);
    }

    bool CheckReplay(const LocalReplay& stream,bool dlc) const {
        return stream.header.mInfo && SkirmishFileCheck::Accept(*stream.header.mInfo,dlc,packs);
    }

    void Collect() {
        if (replay || !file.empty()) return;
        file=panel.TakeLoad();
        if (file.empty()) replay=panel.TakeReplay();
    }
    ui::Element* Control(const char* name) {
        auto* scene=panel.Current();
        return scene && panel.Visible()?scene->Find(name):nullptr;
    }
};
} // namespace stockplay
