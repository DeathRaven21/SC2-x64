#include "client_native.h"
#include "../src/moho/ClientReplay.h"
#include "clientreplay_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace clients {
struct TapeStream final : gpg::Stream {
    Tape& tape;
    explicit TapeStream(Tape& t) : tape(t) {}
    ~TapeStream() override { Check(!tape.destroyed); tape.destroyed=true; }
    unsigned VirtReadNonBlocking(char* bytes,unsigned n) override { return tape.Read(bytes,n); }
    void VirtUnGetByte(int value) override { tape.Unget(value); }
    bool VirtAtEnd() override { return tape.End(); }
};
struct ReplayDriver : Host,IMessageReceiver {
    static U WordAt(const U* p) { return *p; }
    static unsigned Before(const U* a,const U* b) { return std::int32_t(*a)<std::int32_t(*b); }
    Tape& tape;
    CReplayClient* replay=nullptr;
    explicit ReplayDriver(Tape& t) : Host(2,0,false),tape(t) {}
    void Receive(CMessage& msg,CMessageDispatcher&) override { Packet(msg.Data(),msg.Size()); }
    void Install() {
        BVIntSet valid;
        for (U id:{2,67,187}) valid.Add(id);
        auto stream=std::make_unique<TapeStream>(tape);
        replay=AddReplay(std::move(stream),valid);
        Check(!stream && replay==C(0));
        Check(replay->mNickname=="Replay" && !replay->mIndex && !replay->mId);
        Check(!replay->Latency() && !replay->LastReceiveAge() && !replay->Connection());
        AddLocal("observer",1,84,201);
        Register(0,50,*this);
    }
    void Partial(U limit) {
        HANDLE ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        Check(ready);
        SetEvent(ready);
        {
            std::unique_lock<std::recursive_mutex> lock(mMutex);
            tape.limit=limit;
            replay->Pump();
            Check(tape.pos==limit && !tape.destroyed);
            tape.limit=U(tape.data.size());
        }
        Check(WaitForSingleObject(ready,5000)==WAIT_OBJECT_0);
        SetEvent(nullptr);
        CloseHandle(ready);
        Check(tape.pos==limit);
        Trace();
    }
    void SendReplay(U type,const std::string& data) {
        CMessage message(std::uint8_t(type),unsigned(data.size()));
        std::memcpy(message.Payload(),data.data(),data.size());
        replay->Send(message);
    }
    void Advance() {
        CMessage msg(0,4);
        CMessageStream(msg).WriteUInt32(1);
        Broadcast(msg);
    }
    void PollOnce() { ++ticks; Poll(); }
    void Step(U beat) { Check(AvailableBeat()>=beat); DispatchBeat(beat); }
    void DumpReplay() { replay->Dump(); }
    void Trace() {
        auto& r=*replay;
        std::printf(" r%u%u%u%u-%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",r.mReady,r.mSourceValid,
            r.mEjectPending,r.mEjected,tape.pos,r.mReader.Received(),r.mCommandSource,r.mQueuedBeat,
            r.mDispatchedBeat,r.mAvailableBeatRemote,r.mLatestBeatDispatchedRemote,r.mLatestAckReceived[0],
            r.mLatestAckReceived[1],mDispatchedBeat,mAvailableBeat,mFullyQueuedBeat,mPartiallyQueuedBeat);
    }
};
void StopWhileWaiting() {
    Tape tape(0);
    tape.limit=0;
    {
        ReplayDriver driver(tape);
        driver.Install();
        driver.replay->Pump();
    }
    Check(tape.destroyed);
}
} // namespace clients
int main(int argc,char** argv) {
    clients::Capture logs;
    clients::StopWhileWaiting();
    return clients::Replays<clients::ReplayDriver>(argc>1?std::atoi(argv[1]):128);
}
