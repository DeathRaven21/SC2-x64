#pragma once
#include "stock_world_input.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/SimulationTime.h"
#include "../src/moho/SimDriverConsole.h"
#include <algorithm>
#include <cmath>

namespace stockplay {
// The synchronous offline player has no issue worker. Keep its regular
// clock, but dispatch pause and subsequent commands through their actual
// simulation beats. A paused beat publishes a frame without a running tick.
class LocalClock {
    double accumulator=0,pending=0;
    bool runningAhead=false;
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
    // SimSaveDriver::Issue (0x869c20) uses net_Lag to close input ahead
    // of the presented frame. At 10 ticks/s, a 500 ms lead closes five
    // beats. Orders then arrive on the sixth. The rate is the effective
    // simulation speed and the issue worker caps its lead at two seconds.
    static unsigned Lead(int speed,float lag) {
        if (!(lag>0)) return 0;
        const float interval=Moho::SecondsPerTick/Moho::GameSpeedMultiplier(speed)*1000.f;
        const float rate=1.f/interval;
        return unsigned(std::min(99.f,std::min(rate*2000.f,rate*lag)));
    }
    float PendingFraction() const { return float(accumulator*10); }
    void Start(stockworld::Session& s) {
        runningAhead=!s.launch.replay && !s.client.peerBeat;
        Refill(s);
    }
    void Refill(stockworld::Session& s) const {
        if (!runningAhead || s.sim.mStopped || s.sim.mPausedBy!=-1) return;
        const auto before=s.client.queued;
        s.client.Reserve(Lead(s.client.clients.EffectiveGameSpeed(),Moho::SimDriverConsole::Lag));
        s.driver.mBeat+=s.client.queued-before;
    }
    template<class Beat>
    void Update(stockworld::Session& s,bool held,double dt,float& fraction,Beat beat) {
        if (s.launch.replay || s.sim.mStopped || !std::isfinite(dt) || dt<0) return;
        auto issue=[&] {
            // Clear the submitted batch before running callbacks so an
            // order issued by the new frame still owns its own timestamp.
            s.driver.mPendingSince=0;
            beat();
            // A pause can arrive with already submitted beats in the
            // queue. Consume them before waiting for a resume request.
            while (s.sim.mPausedBy!=-1 && !s.sim.mStopped && s.client.queued) beat();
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
                fraction=1;
                return;
            }
            if (s.sim.mStopped) return;
        }
        fraction=PendingFraction();
    }
};
} // namespace stockplay
