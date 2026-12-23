#pragma once
#include "stock_replay_session.h"
#include "../src/moho/ReplayHud.h"
#include "../src/moho/SimDriverInput.h"
#include "../src/moho/SimulationTime.h"
#include <cmath>
#include <utility>

namespace stockreplay {
// The observer drives the playback clock and camera. Only the recorded
// client supplies simulation commands. The owner may draw the final frame
// until the lit End button is pressed.
class Controller {
    stockworld::Session& world;
    Playback& playback;
    const ui::Element* pressed=nullptr;
    double fraction=0;
    bool victory=false;
public:
    ui::ReplayHud hud;
    Controller(stockworld::Session& s,Playback& player):world(s),playback(player) {
        Require(s.launch.replay && s.db.mSource==255 && s.input.pad.thirdActive,"replay observer required");
    }
    Controller(const Controller&)=delete;
    Controller& operator=(const Controller&)=delete;

    void Observe(const SimFrame& frame) { victory|=frame.mVictoryStats; }
    bool Victory() const { return victory; }
    bool Paused() const { return world.input.pad.thirdBlock; }
    bool Finished() const { return playback.Finished() || world.receiver.stopped; }
    bool ReturnToTitle() const { return playback.EndRequested(); }
    int Speed() const { return playback.Speed(); }
    float Fraction() const { return Finished()?1.f:float(fraction); }
    const ui::Element* Pressed() const { return pressed; }

    void Refresh() {
        hud.Update(world.receiver.tick,Fraction(),Speed(),Paused(),Finished());
    }
    bool Apply(ui::ReplayAction action) {
        if (Finished() && action!=ui::ReplayAction::End) return false;
        if (action==ui::ReplayAction::Pause) {
            // Use the replay client's local hold path and preserve its
            // notifications. The recorded stream is never sent a pause.
            const bool before=Paused();
            if (before) world.input.RequestResume();
            else world.input.RequestPause();
            playback.Pause(Paused());
            if (Paused()==before) return false;
        } else if (!playback.Apply(action)) return false;
        Refresh();
        return true;
    }
    bool Focus(int army) {
        if (Finished() || !world.input.CanFocusArmy(army)) return false;
        world.input.RequestFocusArmy(army);
        return true;
    }
    void CancelPointer() { pressed=nullptr; }
    bool Button(bool down,int x,int y,unsigned button=1) {
        if (button!=1) return hud.Hit(x,y);
        auto* hit=hud.Pick(x,y);
        if (down) {
            pressed=hit;
            return hit || hud.Hit(x,y);
        }
        auto* prior=std::exchange(pressed,nullptr);
        if (prior && prior==hit) Apply(hud.Click(*hit));
        return prior || hit || hud.Hit(x,y);
    }

    void Update(double dt) {
        playback.Pause(Paused());
        if (dt>0 && std::isfinite(dt) && !Paused() && !Finished()) {
            fraction+=dt*10.*GameSpeedMultiplier(Speed());
            while (fraction>=1. && !Finished()) {
                world.driver.SetCameras({world.camera});
                InputSnapshot state;
                state.Capture(world.driver);
                if (!playback.Step(&state)) break;
                fraction-=1.;
            }
        }
        Refresh();
    }
};
} // namespace stockreplay
