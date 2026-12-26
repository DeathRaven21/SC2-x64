#pragma once
#include "../src/moho/LocalSaveMenus.h"
#include "../src/moho/LocalReplay.h"
#include "../src/moho/LocalSaveSlots.h"
#include "../src/moho/UIDialog.h"
#include "stock_play_window.h"
#include "stock_save_session.h"
#include "stock_replay_session.h"

namespace stockplay {
// Title selections leave the menu through the outer launch loop. The
// scene stack owns input, hover, list scrolling and all modal dialogs.
struct MenuLoad {
    LocalSaveMenus panel;
    std::string file;
    std::unique_ptr<LocalReplay> replay;
    std::unique_ptr<SavedGameLaunch> prepared;

    MenuLoad(ui::SceneRuntime& ui,lua_State* L,SessionLaunchQueue& queue,UIDialog& dialog)
        :panel(ui,L,queue,&dialog) {
        panel.SetSkirmishReader([this](const std::string& name) {
            prepared=stocksave::ReadSkirmish(name);
            return bool(prepared);
        });
        panel.SetCampaignReader([this](const std::string& name) {
            prepared=stocksave::Session::ReadCampaign(name);
            return bool(prepared);
        });
    }

    // LocalReplay checks the command stream. A well-formed recording
    // can still describe a missing map or invalid seats. Use the same
    // decoder as playback while the original menu can still report it.
    static bool CheckReplay(const LocalReplay& stream) {
        if (!stream.header.mInfo) return false;
        try {
            bool ai=false;
            auto match=stockreplay::detail::Describe(*stream.header.mInfo,ai);
            return STIMap::HasTerrain((match.Base()+".scmap").c_str());
        } catch (const std::exception&) {
            return false;
        }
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
