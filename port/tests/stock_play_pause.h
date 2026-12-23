#pragma once
#include "stock_world_input.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/GamePauseMenu.h"

namespace stockplay {
// In a local game the clock follows UserWorldInput, including keyboard
// and Lua requests. The replay observer owns its separate playback clock.
class PlayerPause final : public Moho::Listener<bool> {
    stockworld::Session& s;
    bool& paused;
    bool beforeMenu=false;
    unsigned panels=0;
    Moho::ui::GamePauseHost* owner=nullptr;
    std::function<bool()> previousGuard;
    std::function<void()> previousPause,previousResume;
    void OnEvent(bool value) override { paused=value || panels; }
public:
    PlayerPause(stockworld::Session& session,bool& clock) : s(session),paused(clock) {
        if (!s.launch.replay) s.input.pause.changed.Subscribe(*this);
    }
    ~PlayerPause() {
        if (!owner) return;
        owner->pause=std::move(previousPause);
        owner->resume=std::move(previousResume);
        if (!s.launch.replay) s.session.blockPause=std::move(previousGuard);
    }
    // Save/load and options close the main menu and request their own
    // pause. A menu over a manual pause must release only its own hold.
    void Enter() {
        if (!panels) beforeMenu=paused;
        ++panels;
        s.input.RequestPause();
        paused=true;
    }
    void Leave() {
        if (!panels) return;
        --panels;
        s.input.RequestResume();
        if (!panels && (s.launch.replay || s.input.pause.blocked)) paused=beforeMenu;
    }
    void Bind(Moho::ui::GameHud& hud,std::function<void()> suspend={},
              std::function<bool()> otherPanel={}) {
        stockskirmish::Require(!owner,"pause host already bound");
        owner=&hud.PauseHost();
        previousPause=std::move(owner->pause);
        previousResume=std::move(owner->resume);
        owner->pause=[this,suspend=std::move(suspend)] {
            Enter();
            if (suspend) suspend();
        };
        owner->resume=[this] { Leave(); };
        if (s.launch.replay) return;
        // HudController::PauseBlocked (0xbe0c20) checks the dialog, menu,
        // save and options scenes before allowing a Lua toggle.
        previousGuard=std::move(s.session.blockPause);
        s.session.blockPause=[&hud,otherPanel=std::move(otherPanel)] {
            return hud.ConfirmingExit() || hud.PauseMenu().Requested() ||
                   (otherPanel && otherPanel());
        };
    }
};
} // namespace stockplay
