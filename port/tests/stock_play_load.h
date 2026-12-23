#pragma once
#include "../src/moho/LocalSaveMenus.h"
#include "../src/moho/LocalReplay.h"
#include "../src/moho/LocalSaveSlots.h"
#include "../src/moho/UIDialog.h"
#include "stock_play_window.h"
#include "stock_save_session.h"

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
