#pragma once
#include "stock_world_input.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/SimulationTime.h"
#include <cmath>

namespace stockplay {
// The synchronous offline player has no issue worker. Keep its regular
// clock, but dispatch pause and subsequent commands through their actual
// simulation beats. A paused beat publishes a frame without a running tick.
class LocalClock {
    double accumulator=0,pending=0;
    static bool CanPublishPause(stockworld::Session& s) {
        if (!s.input.pad.secondActive || !s.input.pad.secondBlock ||
            s.input.pause.blocked || s.client.peerBeat) return false;
        // Command-line fixtures may have a zero pause allowance. Do not
        // tick a held world merely to submit a request the sink will refuse.
        auto& players=Moho::SIM_Control(s.sim).players;
        const unsigned source=s.db.mSource;
        return source!=255 && source<players.size() && players[source].pauses!=0;
    }
public:
    template<class Beat>
    void Update(stockworld::Session& s,bool held,double dt,float& fraction,Beat beat) {
        if (s.launch.replay || s.sim.mStopped || !std::isfinite(dt) || dt<0) return;
        auto issue=[&] {
            // Clear the submitted batch before running callbacks so an
            // order issued by the new frame still owns its own timestamp.
            s.driver.mPendingSince=0;
            beat();
        };
        if (s.sim.mPausedBy!=-1 && !s.client.peerBeat) {
            // SimSaveDriver::Issue (0x869c20), one offline source. A
            // request must have waited strictly over 250 real milliseconds.
            if (!s.driver.mPendingSince) { pending=0;return; }
            pending+=dt;
            if (pending<=.25) return;
            pending=accumulator=0;
            issue();
            if (s.sim.mPausedBy==-1) fraction=0;
            return;
        }
        pending=0;
        if (held && !CanPublishPause(s)) return;
        accumulator+=dt*Moho::GameSpeedMultiplier(s.client.clients.GameSpeed());
        while (accumulator>=.1) {
            issue();
            accumulator-=.1;
            if (s.sim.mPausedBy!=-1) {
                accumulator=0;
                return;
            }
            if (s.sim.mStopped) return;
        }
        fraction=float(accumulator*10);
    }
};
} // namespace stockplay
