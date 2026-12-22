#include "../src/moho/ClientManager.h"
#include "driveroverlay_fixture.h"
#include "../src/moho/DriverOverlay.h"
#include "../src/moho/SimSaveDriver.h"
#include "../src/moho/TimeBarDraw.h"

namespace driveroverlay {
using namespace Moho;
struct Trace : TimeBarRenderer {
    bool quiet=false;
    void Solid(uint32_t color) override { floats::Print(color); }
    void Quad(const TextureVertex& a,const TextureVertex& b,
              const TextureVertex& c,const TextureVertex& d) override {
        floats::Print(a); floats::Print(b); floats::Print(c); floats::Print(d);
    }
    void Line(const TextureVertex& a,const TextureVertex& b) override {
        floats::Print(a); floats::Print(b);
    }
    Metrics Font(int size,const char* name) override {
        if (!quiet) std::printf("F%d %s ",size,name);
        return {font.height,font.ascent,font.leading};
    }
    float Width(const char* text) override { return Measure(text); }
    void Text(const char* s,gpg::Vector3 pos,gpg::Vector3 u,gpg::Vector3 v,
              uint32_t color,float limit) override {
        driveroverlay::Text(s,pos,u,v,color,limit);
    }
};

struct Peer final : CClientBase {
    using CClientBase::CClientBase;
    float Latency() const override { return Ping(mIndex); }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage&) override { std::abort(); }
    INetConnection* Connection() const override { return nullptr; }
    void Dump() const override { std::abort(); }
};
struct Native : CClientManagerImpl {
    using CClientManagerImpl::CClientManagerImpl;
    void Progress(bool ready,U dispatched,U available,U full,U partial) {
        mEveryoneIsReady=ready;
        mDispatchedBeat=dispatched;
        mAvailableBeat=available;
        mFullyQueuedBeat=full;
        mPartiallyQueuedBeat=partial;
    }
    void Set(U i,const clients::State& s) {
        auto c=Client(i);
        c->mQueuedBeat=s.queued; c->mDispatchedBeat=s.dispatched;
        c->mAvailableBeatRemote=s.available; c->mLatestBeatDispatchedRemote=s.remote;
        c->mReady=s.ready; c->mEjectPending=s.pending; c->mEjected=s.ejected;
        c->mSpeedLimit=s.limit;
    }
    void Ack(U i,U j,U beat) { Client(i)->mLatestAckReceived[j]=beat; }
    ClientWait WaitStatus() const override {
        auto status=CClientManagerImpl::WaitStatus();
        status.mMilliseconds=float((trial%509)*7*1000./1024.);
        return status;
    }
    SimStepTiming timing;
    DriverOverlay view{timing,0,0,0};
    void Add(const std::string& name,U i) {
        BVIntSet sources;
        sources.Add(100+i);
        ResetAck(i);
        mClients[i]=std::make_unique<Peer>(*this,name.c_str(),i,42+i,sources,100+i);
    }
    void Clock() {
        mWeAreReady=true;
    }
    void Push(float value) { timing.samples.Push(value); }
    void State(U next,U issued,U queued,U a,U b,U c,int speed) {
        view.next=next;
        view.issued=issued;
        view.queued=queued;
        timing.over100=a;
        timing.over500=b;
        timing.over1000=c;
        timing.speedLimit=speed;
    }
    void Draw(float x,float y,float ax,float ay) {
        Trace trace;
        view.DrawTiming(trace);
        view.DrawClients(trace,*this,x,y,ax,ay);
    }
};
static void CheckColumns() {
    struct Oversized final : Native {
        Oversized() : Native(0,0,false) {}
        unsigned ClientCount() const override { return 0x10000000u-7; }
    } client;
    Trace trace;
    trace.quiet=true;
    try {
        client.view.DrawClients(trace,client,0,0,0,0);
        std::abort();
    } catch (const std::length_error& e) {
        Check(!std::strcmp(e.what(),"vector<T> too long"));
    }
}
} // namespace driveroverlay
int main(int argc,char** argv) {
    int rc=driveroverlay::Exercise<driveroverlay::Native>(argc,argv);
    driveroverlay::CheckColumns();
    return rc;
}
