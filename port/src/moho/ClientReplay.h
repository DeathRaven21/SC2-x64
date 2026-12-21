#pragma once
#include "Client.h"
#include <condition_variable>
#include <thread>

namespace Moho {
// The replay owns its command stream and occupies slot zero. Reading
// commands stays on the client thread. The helper waits for byte availability.
class CReplayClient final : public CClientBase {
public:
    CReplayClient(CClientManagerImpl&,std::unique_ptr<gpg::Stream>,const BVIntSet&);
    ~CReplayClient() override;
    float Latency() const override { return 0; }                              // 0x5db5d0
    float LastReceiveAge() const override { return 0; }                       // 0x5db5e0
    void Send(const CMessage&) override;                                     // 0x5dd4d0
    INetConnection* Connection() const override { return nullptr; }           // 0x5db5f0
    void Dump() const override;
    void AfterPoll() override { Pump(); }
    void Pump();                                                             // 0x5dcf60
    std::unique_ptr<gpg::Stream> mStream;
    CMessageReader mReader;
    ClientBeat mReplayBeat=0;
    bool mSourceValid=false;
private:
    void WaitForData();                                                       // 0x5dd300
    bool Readable();
    void Acknowledge(unsigned index,ClientBeat beat);
    std::thread mWorker;
    std::condition_variable_any mChanged;
    bool mWaiting=false,mStop=false;
};
} // namespace Moho
