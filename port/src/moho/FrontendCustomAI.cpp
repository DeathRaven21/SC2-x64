#include "FrontendSkirmish.h"
#include "UISceneConsole.h"
#include "UISceneButton.h"

namespace Moho {
void FrontendSkirmish::BindCustomAI() {
    namespace ai=UICustomAI;
    setupHost.customAI=&customAI;
    auto& lobby=customLobby;
    lobby.sessionValue=[](GameSessionManager& manager) { return manager.DefaultAITeam(); };
    lobby.markSlot=[](GameSessionManager& manager,unsigned char seat) { manager.SetSlotBit(seat); };
    lobby.addPlayer=[](GameSessionManager& manager,GSMPlayerData& player,unsigned& reason) {
        return manager.InsertPlayer(player,reason);
    };
    lobby.submitPlayer=[this](GameSessionManager& manager,const GSMPlayerData& player,unsigned id) {
        if (&manager!=setupHost.session || &manager!=front.sessions->Current()) return;
        if (setupHost.submitPlayer) setupHost.submitPlayer(player);
        else manager.SubmitPlayer(player,id);
    };

    auto& editor=customHost;
    editor.lua=host.state;
    editor.lobby=&lobby;
    editor.load=setupHost.load;
    editor.remove=setupHost.remove;
    editor.unbind=setupHost.unbind;
    editor.clearHighlight=[this](ui::Element& e) {
        e.checked=false;
        if (setupHost.refresh) setupHost.refresh(e);
    };
    editor.bind=[this](const char* key,ai::Action action) {
        host.runtime.actions.Bind(key,[this,action](auto& item,const auto& event,const auto&) {
            if (!customAI.open || customLobby.session!=setupHost.session ||
                customLobby.session!=front.sessions->Current()) return false;
            // A motion event updates only the bar currently held down. The
            // status bar has already consumed the pointer coordinate.
            if (action==ai::Action::SetRange) {
                for (auto& row:customAI.rows)
                    if (row->bar==&item) row->barActive=item.buttonPressed;
            }
            if (action==ai::Action::OK) {
                // Both the normal and custom AI paths reserve names from
                // the same pool. Do not reserve one when opening the editor.
                customLobby.names=setup.names;
                customLobby.random=setupHost.random;
                customLobby.reader=setupHost.reader;
            }
            auto handled=customAI.Dispatch(action,event,&item);
            if (action==ai::Action::ShowDropdown) {
                // The PC popup clears the selected arrow when a list choice
                // closes it. The toggle widget owns the checked state.
                for (auto& row:customAI.rows)
                    if (row->button) row->highlighted=row->button==customAI.selection;
            }
            if (action==ai::Action::OK) setup.names=std::move(customLobby.names);
            return handled;
        });
    };
    editor.opened=[this] {
        host.runtime.stack.Raise(customAI.scene);
        // Closing during button release drops the borrowed hover pointer.
        // These two buttons survive the dynamic rows and never get its exit.
        for (auto* name:{"b_accept","b_cancel"}) {
            if (auto* button=customAI.scene->Find(name)) {
                button->buttonPressed=false;
                ui::SetButtonState(*button,0,setupHost.refresh);
            }
        }
        for (auto& row:customAI.rows) if (row->bar) row->bar->style.barInteractive=true;
        if (prepareCustomAI) prepareCustomAI();
    };
    editor.closing=[this] {
        // Controls for this set of script definitions are about to go away.
        // Drop borrowed input pointers before detaching any of their layers.
        if (releaseCustomAI) releaseCustomAI();
        auto& ui=host.runtime;
        for (auto* item:customAI.scene->Layers()) {
            if (ui.host.capture==item) ui.host.capture=nullptr;
            if (ui.ticks.focus==item) ui.ticks.SetFocus(nullptr);
        }
    };
    host.customAI.shutdown=[this] {
        CloseCustomAI();
        if (customAI.initialized) customAI.Shutdown();
        customAI.scene=nullptr;
        customLobby.session=nullptr;
    };
}

void FrontendSkirmish::CloseCustomAI() {
    if (customAI.open) customAI.Show(false,-1);
}
} // namespace Moho
