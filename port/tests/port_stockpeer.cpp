#include "stock_peer_fixture.h"
namespace localpeer {
static void RunPeer(Pipes& pipes,Sim& sim,freshproduction::LocalClient& client,LocalReplayRecording& recording) {
    Check(sim.mArmies.size()==2 && sim.mConsole.mNames.size()==2,"two players");
    for (unsigned i=0;i<2;++i) {
        auto& sources=sim.mArmies.at(i)->mVariable.mSetC0;
        Check(sources.Count()==1 && sources.Contains(i),"launch source assignment");
    }
    SimulationCommandSink sink(sim);
    CDecoder decoder(sink,{},sim.mRules,sim.mLua);
    Check(recording.Start(filename,decoder),"recording failed");
    Session peer(pipes,decoder);
    CMarshaller send(peer.Clients());
    send.SetCommandSource(pipes.seat);
    Orders commands{pipes.seat};
    Observation result;
    SimChecksum last;
    client.onFrame=[&](const SimFrame& frame) { last=result.Inspect(sim,frame); };
    unsigned checks=0;
    for (unsigned beat=1;beat<=steps;++beat) {
        if (beat>1 && (beat-2)%SIM_ChecksumPeriod(sim)==0) {
            send.CheckSync(SIM_Control(sim).history[(beat-2)&127],beat-2);
            ++checks;
        }
        commands.Submit(sim,send);
        send.Advance(1);
        peer.Dispatch(beat);
        // Use the player's publication path so the score observer and
        // the peer see the same Sync payload before it is consumed.
        client.Publish();
    }
    client.onFrame={};
    peer.Stop(steps,sim.mCommandSequence,last);
    result.Finish(sim);
    Check(checks==12 && commands.submitted==3,"peer input count");
    Check(recording.Beats()==steps && recording.Finish(),"peer recording");
    std::printf("agreed %u checks %u disconnected\n",steps,checks);
}

static void Replay(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& control) {
    Observation result;
    client.onFrame=[&](const SimFrame& frame) { result.Inspect(sim,frame); };
    while (control.Step()) {}
    client.onFrame={};
    result.Finish(sim);
}

} // namespace localpeer

int main(int argc,char** argv) {
    using namespace localpeer;
    if (argc!=3 && argc!=5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        UserUnit::RegisterReflection();
        auto before=Instances();
        int status;
        if (argc==3 && !std::strcmp(argv[2],"play")) {
            status=stockreplay::Run(filename,Replay,argv[1]);
        } else if (argc==5 && (!std::strcmp(argv[2],"0") || !std::strcmp(argv[2],"1"))) {
            Pipes pipes(unsigned(argv[2][0]-'0'),Handle(argv[3]),Handle(argv[4]));
            stockskirmish::Match match;
            match.sides.at(1).personality.clear();
            LocalReplayRecording record;
            auto game=[&](Sim& sim,freshproduction::LocalClient& client) { RunPeer(pipes,sim,client,record); };
            auto launch=[&](LaunchInfoNew& info) { Check(record.Capture(info),"launch capture"); };
            status=stockskirmish::Run(false,game,argv[1],nullptr,nullptr,true,&match,launch);
            Check(pipes.Closed() && pipes.fragments,"transport release");
            std::printf("transport seat %u sent %u received %u split %u shutdown %u\n",pipes.seat,
                        pipes.sent,pipes.received,pipes.fragments,pipes.shutdowns);
        } else return 2;
        Check(Instances()==before,"session teardown");
        std::puts("released");
        return status;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Peer test failed at %s\n",error.what());
        return 1;
    }
}
