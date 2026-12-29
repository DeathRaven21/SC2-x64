#pragma once
#include "stock_play_frontend.h"
#include "stock_play_result_notice.h"
#include "stock_player_ui.h"

namespace stockplay {
// One fresh or restored local game. The title VM supplies the result scenes, font
// metrics and localization. The user VM owns the timed in-game notices.
struct PlayerResults {
    PlayerUI& panels;
    Controls& controls;
    MenuLaunchState& menu;
    ui::ScenePainter painter;
    ResultNotice notices;
    std::unique_ptr<SkirmishResults> owner;
    SkirmishResults& view;
    bool resigned=false;

    static SkirmishResults& RequireOwner(const std::unique_ptr<SkirmishResults>& p) {
        if (!p) throw std::runtime_error("Missing skirmish results owner");
        return *p;
    }
    PlayerResults(PlayerUI& ui,MenuLaunchState& state,stocksave::Session& slot,MatchRecording* recording)
        :panels(ui),controls(ui.controls),menu(state),painter(menu.textures.device),
         owner((slot.Loaded() || !dynamic_cast<SCGameSessionManager*>(slot.SkirmishManager().get()))?
                 SkirmishResults::Restore(controls.s,menu.context,slot):
                 std::make_unique<SkirmishResults>(controls.s,menu.context,*menu.pending,menu.results,recording)),
         view(RequireOwner(owner)) {
        if (!painter.Initialize(menu.context.L)) throw std::runtime_error(painter.Error());
        view.BindPainter(painter);
    }
    ~PlayerResults() { view.Shutdown(); }

    void Bind() {
        notices.Bind(controls.s,menu.context,view.ActiveManager());
        view.BindPause(panels.hud.PauseHost(),[this] {
            resigned=true;
            panels.hud.ShowMenu(false);
            // A player may have paused manually before opening the menu.
            if (controls.s.input.pause.depth>0) controls.s.driver.Resume();
        });
        auto next=std::move(controls.intercept);
        controls.intercept=[this,next](Window::Input event) {
            if (!view.Visible()) return next && next(event);
            controls.PanelPointer(event);
            const bool used=view.Input(event.type,event.key,event.point);
            view.Change(panels.files.change);
            return used;
        };
    }

    // Submit the final stopped publication only after the client returns
    // from its last simulation step. Never recurse into the frame callback.
    void Beat() {
        notices.Update(controls.s);
        view.Update();
        view.Change(panels.files.change);
    }
    // The PC draws the score snapshot immediately, while UserSync still
    // delivers commander loss, destruction effects and the result music.
    bool Finishing() const { return resigned && notices.lastMusic.empty() && !controls.s.sim.mStopped; }
    bool Visible() const { return view.Visible(); }
    void Draw(PrimBatcher& batch,float elapsed) {
        if (view.Visible()) {
            // This offline player has no platform persona. Use the real local
            // roster entry only while the PC layout still has its placeholder.
            if (auto* tag=view.Find("label_gamertag");tag && tag->style.text=="GamerTag") {
                const auto& local=view.ActiveManager().LocalPlayer();
                if (local.mUnknown10!=~0u && !local.mUnknown2B && !local.mUnknown40.empty())
                    tag->style.text=local.mUnknown40;
            }
            view.Draw(batch,painter,elapsed);
        } else {
            auto& layers=panels.production.layers;
            layers.frame->OnFrame(elapsed);
            layers.Draw(batch);
        }
    }
};
} // namespace stockplay
