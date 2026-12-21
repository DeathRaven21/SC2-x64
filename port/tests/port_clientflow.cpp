#include "client_native.h"
#include "../src/moho/ClientConsole.h"
#include "clientflow_fixture.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace clients {
struct FlowDriver : Host,IClientEvents,IMessageReceiver {
    HANDLE signal=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    FlowDriver(U n,bool changes) : Host(n,3,changes) {
        Check(signal);
        mLastDisconnectedId=0;
        SetEvents(this);
        Register(0,50,*this);
        for (U i=0;i<n;++i) {
            auto name=Nickname(i);
            if (i) AddNull(name.c_str(),i,42+i,100+i);
            else AddLocal(name.c_str(),i,42+i,100+i);
        }
        Check(LocalClient()==C(0));
        Check(!C(0)->Latency() && !C(0)->LastReceiveAge() && !C(0)->Connection());
        SetEvent(signal);
    }
    ~FlowDriver() override { SetEvent(nullptr); CloseHandle(signal); }
    void Broadcast(const CMessage& msg) override {
        Packet(msg.Data(),msg.Size());
        CClientManagerImpl::Broadcast(msg);
    }
    void OnDisconnected(IClient& c) override { std::printf(" left%u",c.mIndex); }
    void OnEjectRequest(IClient& target,IClient& from) override {
        std::printf(" request%u/%u",target.mIndex,from.mIndex);
    }
    void OnPayload(IClient& c,const gpg::MemBuffer<const char>& data) override {
        Payload(c.mIndex,data.mBegin,unsigned(data.Size()));
    }
    void OnGameSpeed(IClient& c,int speed) override { std::printf(" speed%u=%d",c.mIndex,speed); }
    void OnWait(const ClientWait& wait) override { std::printf(" wait(%s)",wait.ToString().c_str()); }
    void OnResume() override { std::printf(" resume"); }
    void Receive(CMessage& msg,CMessageDispatcher& dispatcher) override {
        Check(dispatcher.Receiver(msg.Type())==this);
        std::printf(" rx");
        Packet(msg.Data(),msg.Size());
    }
    void Send(U i,U type,const std::string& data) {
        CMessage msg(std::uint8_t(type),unsigned(data.size()));
        std::memcpy(msg.Payload(),data.data(),data.size());
        if (!i) C(0)->Send(msg);
        else {
            std::lock_guard<std::recursive_mutex> lock(mMutex);
            C(i)->Process(msg);
        }
    }
    void Speed(int v) { RequestGameSpeed(v); }
    void Notify() { NotifyLocal(); }
    void DumpLocal() { C(0)->Dump(); }
    void Dispatch(U beat) {
        Check(AvailableBeat()>=beat);
        DispatchBeat(beat);
        Trace();
    }
    void Delay(float ms) { ClientConsole::ReceivedBeatDelay=ms; }
    void Step(U elapsed) {
        ticks+=elapsed;
        CClientManagerImpl::Poll();
        Trace();
    }
    void Trace() {
        Check(!mPolling);
        auto status=WaitForSingleObject(signal,0);
        Check(status==WAIT_OBJECT_0 || status==WAIT_TIMEOUT);
        std::printf(" %u%u/%u,%u,%u,%u,%u,%u,%u,%u,%u",mEveryoneIsReady,unsigned(status==WAIT_OBJECT_0),
            mDispatchedBeat,mAvailableBeat,mFullyQueuedBeat,mPartiallyQueuedBeat,mAckMask,mLatestRemote,
            mCommandSource,unsigned(mGameSpeed),mLastDisconnectedId);
        for (auto& c:mClients) {
            std::printf(" c%u%u%u-%u,%u,%u,%u,%u,%u,%u",c->mReady,c->mEjectPending,c->mEjected,c->mCommandSource,
                c->mQueuedBeat,c->mDispatchedBeat,c->mAvailableBeatRemote,c->mLatestBeatDispatchedRemote,
                unsigned(c->mSpeedLimit),unsigned(c->mValidCommandSources.Count()));
            for (auto a:c->mLatestAckReceived) std::printf(",%u",a);
        }
    }
};
} // namespace clients
int main(int argc,char** argv) {
    clients::Capture capture;
    return clients::Flow<clients::FlowDriver>(argc>1 ? std::atoi(argv[1]) : 256);
}
