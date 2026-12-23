#pragma once
#include "freshspawn_native.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/LaunchInfo.h"
#include <functional>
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
    // Only a file-backed replay sets this limit. The replay client queues
    // an extra quit/advance on EOF which must not become a recorded frame.
    unsigned replayBeats=0;
    bool AtReplayEnd() const { return replayBeats && beat>=replayBeats; }
    SimFramePublisher publisher{sim};
    std::function<void(const SimFrame&)> onFrame;
    // An observer can check the published payload even when a checkpoint
    // installs and removes several different player views.
    std::function<void(const SimFrame&)> observePublication;
    void Publish(bool initial=false,const InputSnapshot* input=nullptr) {
        auto frame=input?publisher.Publish(*input):publisher.Publish(initial);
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
    bool TryAdvance(const InputSnapshot* input=nullptr) {
        if (AtReplayEnd()) return false;
        if (peerBeat) {
            if (!peerBeat(beat+1)) return false;
        } else send.Advance(1);
        clients.DispatchBeat(++beat);
        if (onFrame) {
            if (!PublishRestored()) Publish(false,input);
        } else if (peerBeat) Publish(false,input);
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
