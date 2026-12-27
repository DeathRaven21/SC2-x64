#pragma once
#include "freshspawn_native.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/SimChecksum.h"
#include "../src/moho/LaunchInfo.h"
#include <functional>
#include <optional>
#include <thread>
#include <chrono>

namespace freshproduction {
// A single offline command source driving the active simulation through
// the real wire encoder, local client's beat queue and wire decoder.
struct LocalClient {
    Sim& sim;
    const LaunchInfoBase* launch=nullptr;                                     // borrowed during the match
    SimulationCommandSink sink{sim};
    // A resumed launch already has a local player. Keep its manager alive
    // through the final decoder and marshaller call, exactly as on startup.
    bool initialFrame=false;
    std::unique_ptr<IClientManager> owner;
    IClientManager& clients;
    CMarshaller send{clients};
    CDecoder decoder{sink,{},sim.mRules,sim.mLua};
    unsigned beat=0;
    // Running ahead means closing input for future beats. The simulation
    // still consumes exactly one beat per step, including when paused.
    unsigned queued=0;
    void Reserve(unsigned count) {
        if (count<=queued) return;
        send.Advance(count-queued);
        queued=count;
    }
    // Only a file-backed replay sets this limit. The replay client queues
    // an extra quit/advance on EOF which must not become a recorded frame.
    unsigned replayBeats=0;
    bool openingFramePending=false;
    bool sendSyncReports=false;
    bool publishedStop=false;
    bool AtReplayEnd() const { return replayBeats && beat>=replayBeats; }
    SimFramePublisher publisher{sim};
    std::function<void(const SimFrame&)> onFrame;
    // An observer can check the published payload even when a checkpoint
    // installs and removes several different player views.
    std::function<void(const SimFrame&)> observePublication;
    // Trace at the PC "Sync start" site, before publishing the frame
    // retires commands and updates the running value.
    std::optional<SimChecksum> traceBeforePublication;
    void Publish(bool initial=false,const InputSnapshot* input=nullptr) {
        if (traceBeforePublication) sim.mSync.Final(traceBeforePublication->data());
        auto frame=input?publisher.Publish(*input):publisher.Publish(initial);
        // The tick that processes a quit may already set sim.mStopped.
        // Its stopped frame is published on the next beat.
        publishedStop=frame.mStopped;
        // The publisher has just finalized this beat. Route its report
        // through the ordinary local command stream before the next advance.
        if (sendSyncReports && frame.mBeat%SIM_ChecksumPeriod(sim)==0) {
            SimChecksum value{};
            if (SIM_ReadChecksum(sim,frame.mBeat,value)) send.CheckSync(value,frame.mBeat);
        }
        if (observePublication) observePublication(frame);
        if (onFrame) onFrame(frame);
    }
    // A peer submits each beat once and waits for both acknowledgements.
    std::function<bool(unsigned)> peerBeat;
    explicit LocalClient(Sim& s,std::unique_ptr<IClientManager> loaded={},
                         int speed=1,bool adjustable=false)
        : sim(s),initialFrame(bool(loaded)),
          owner(loaded?std::move(loaded):CreateClientManager(1,speed,adjustable)),clients(*owner) {
        if (!initialFrame) clients.AddLocal("local",0,42,0);
        clients.Register(0,31,decoder);
        // A replay spectator has no live command source.
        auto* local=clients.LocalClient();
        if (local && local->mCommandSource!=255) send.SetCommandSource(local->mCommandSource);
    }
    // Rebuild the complete player snapshot without issuing an extra order
    // or advancing the simulation past the saved tick.
    bool PublishRestored() {
        if (!initialFrame || !onFrame) return false;
        initialFrame=false;
        Publish(true);
        return true;
    }
    bool PublishOpening(const InputSnapshot* input=nullptr) {
        // The PC driver (0x86bc30) publishes the starting state before
        // dispatching beat one. Wait for the observer to bind so it also
        // receives the opening armies, units and Lua Sync data.
        if (!openingFramePending) return false;
        openingFramePending=false;
        Publish(false,input);
        return true;
    }
    bool TryAdvance(const InputSnapshot* input=nullptr) {
        if (AtReplayEnd()) return false;
        PublishOpening(input);
        if (peerBeat) {
            if (!peerBeat(beat+1)) return false;
        } else if (queued) --queued;
        else send.Advance(1);
        clients.DispatchBeat(++beat);
        if (onFrame) {
            if (!PublishRestored()) Publish(false,input);
        } else if (peerBeat || sendSyncReports) Publish(false,input);
        else ++sim.mBeat;
        return true;
    }
    void Advance(const InputSnapshot* input=nullptr) {
        while (!AtReplayEnd() && !TryAdvance(input))
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    void ShowState() const {
        using armycreate::Show;
        Show(sim.mTick);
        gpg::MD5Digest digest;
        sim.mSync.Final(digest.data());
        for (auto word:digest) Show(word);
    }
};
} // namespace freshproduction
