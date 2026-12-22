#include "asyncnetwork_native.h"
#include "LeaderboardUpdater.h"
#include "boardworker_fixture.h"

namespace boardworker {
struct Native {
    asyncnetwork::Queue queue;
    Moho::LeaderboardUpdater worker{queue.Services()};
    void Start() { worker.Start(); }
    void Stop() { worker.Stop(); }
    void Wait() {
        queue.waitPump=true;
        worker.Wait();
        queue.waitPump=false;
    }
    void Pump() { queue.Pump(); }
    void Reset() { worker.Reset(); }
    void Show() {
        State(U(worker.Current()),worker.Running(),worker.Complete(),worker.Active());
    }
};
} // namespace boardworker
int main(int argc,char** argv) { return boardworker::Run<boardworker::Native>(argc,argv); }