#include "asyncnetwork_native.h"
#include <thread>

namespace asyncnetwork {
using NetworkCall=Moho::AsyncThreadedNetworkCall;
struct Native : Queue,NetworkCall {
    U polls=0;
    Status result=Status::Idle;
    Native():NetworkCall(Queue::Services()) {}
    ~Native() override { Stop(); }
    void Begin(Trial t) {
        polls=t.Polls();
        result=Status(t.Result());
        mInterval=t.Interval();
        Start();
    }
    void Show() { std::printf(" state%u.%u",unsigned(Current()),unsigned(Active())); }
    void Wait() {
        waitPump=true;
        NetworkCall::Wait();
        waitPump=false;
    }
    void Execute() override {
        std::printf(" execute");
        if (!polls) mStatus=result;
    }
    void Poll() override {
        NetworkCall::Poll();
        std::printf(" poll");
        Check(polls);
        if (!--polls) mStatus=result;
    }
    void Cancelled() override {
        NetworkCall::Cancelled();
        std::printf(" cancel%u",unsigned(Current()));
    }
    void Completed() override {
        NetworkCall::Completed();
        std::printf(" complete%u",unsigned(Current()));
    }
};

struct Once final : NetworkCall {
    unsigned polls=0;
    bool done=false;
    Once():NetworkCall({{},[](unsigned){std::this_thread::yield();},[](const char*){}}) {}
    ~Once() override { Stop(); }
    void Execute() override {}
    void Poll() override { if (++polls==3) mStatus=Status::Complete; }
    void Completed() override { done=true; }
};
} // namespace asyncnetwork
int main(int argc,char** argv) {
    asyncnetwork::Once once;
    once.Start();
    once.Wait();
    asyncnetwork::Check(once.polls==3 && once.done);
    return asyncnetwork::Run<asyncnetwork::Native>(argc,argv);
}
