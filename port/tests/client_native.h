#pragma once
#include "../src/moho/ClientManager.h"
#include "client_fixture.h"
#include "gpg/Log.h"
#include "gpg/Platform.h"

namespace clients {
using namespace Moho;
inline std::int64_t ticks=3072;
struct Capture : gpg::LogTarget {
    Capture() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override { Log(s); }
};
struct Host : CClientManagerImpl {
    Host(unsigned count,int speed,bool changes) : CClientManagerImpl(count,speed,changes) {
        mEpochMicros=98765;
        Check(ClientCount()==count);
    }
    CClientBase* C(U i) const { return Client(i); }
    void Progress(bool ready,U dispatched,U available,U full,U partial) {
        mEveryoneIsReady=ready;
        mDispatchedBeat=dispatched;
        mAvailableBeat=available;
        mFullyQueuedBeat=full;
        mPartiallyQueuedBeat=partial;
    }
    void Set(U i,const State& s) {
        auto c=C(i);
        c->mQueuedBeat=s.queued; c->mDispatchedBeat=s.dispatched;
        c->mAvailableBeatRemote=s.available; c->mLatestBeatDispatchedRemote=s.remote;
        c->mReady=s.ready; c->mEjectPending=s.pending; c->mEjected=s.ejected;
        c->mSpeedLimit=s.limit;
    }
    void Ack(U i,U j,U beat) { C(i)->mLatestAckReceived[j]=beat; }
    void Wait(U k) {
        mWaitTimer.mStart=ticks-(k%509)*7;
        auto status=WaitStatus();
        std::printf(" %d:%u %s",EveryoneReady(),AvailableBeat(),status.ToString().c_str());
        ClientWait copy(status);
        Check(copy.ToString()==status.ToString());
    }
};
} // namespace clients

void PLAT_QueryPerformanceCounter(std::int64_t* p) { *p=clients::ticks; }
void PLAT_QueryPerformanceFrequency(std::int64_t* p) { *p=1024; }
