#pragma once
#include "ClientManager.h"
#include "SimSaveDriver.h"
#include "SimWorkerHost.h"

namespace Moho {
class CDecoder;
class SimulationCommandSink;
class RRuleGameRulesImpl;
class SimBoot;
struct SimInit;
struct SimSessionOptions;
struct LaunchInfoBase;

struct SimDriverStart {
    std::unique_ptr<IClientManager> clients;
    std::unique_ptr<gpg::Stream> replay;
    std::shared_ptr<LaunchInfoBase> launch;
    unsigned commandSource=0;
};

// Own the collaborators corresponding to the original CSimDriver. The
// worker host and the resources used by the simulation outlive this owner.
class SimDriverRuntime final : private SimIssueHost {
public:
    using Launcher=std::function<std::unique_ptr<SimBoot>(LaunchInfoBase&)>;
    static std::unique_ptr<SimDriverRuntime> Create(SimWorkerHost&,SimDriverStart,
        RRuleGameRulesImpl&,const SimInit&,const SimSessionOptions&);           // 0x86e220
    SimDriverRuntime(SimWorkerHost&,SimDriverStart,Launcher,
                     CSimDriver::Clock clock=gpg::time::GetTicks);             // 0x869300
    ~SimDriverRuntime();                                                       // 0x869780
    SimDriverRuntime(const SimDriverRuntime&)=delete;
    SimDriverRuntime& operator=(const SimDriverRuntime&)=delete;

    CSimDriver& Commands() { return mCommands; }
    SimSaveDriver& Control() { return mControl; }
    void Poll();
    SimFrameQueue::Frame TakeFrame();
    void Shutdown();                                                           // 0x8699f0
private:
    using Lock=SimSaveDriver::Lock;
    void SetupWorker(const char* name,int priority) override;
    void Wait(unsigned milliseconds) override;
    void RunSimulation();                                                      // 0x86bc30
    void RunIssue();
    void StopWorkers(bool pump);
    void CloseEvents() noexcept;

    SimWorkerHost& mHost;
    std::unique_ptr<SimBoot> mBoot;
    std::unique_ptr<IClientManager> mClients;
    std::unique_ptr<gpg::Stream> mReplay;
    std::shared_ptr<LaunchInfoBase> mLaunch;
    Launcher mLauncher;
    CMarshaller mSend;
    std::unique_ptr<SimulationCommandSink> mApply;
    std::unique_ptr<CDecoder> mDecoder;
    std::unique_ptr<SimFramePublisher> mPublisher;
    CSimDriver mCommands;
    SimSaveDriver mControl;
    void* mWake=nullptr;
    std::unique_ptr<SimWorker> mIssue,mWorker;
    bool mStopWorker=false;
};
} // namespace Moho
