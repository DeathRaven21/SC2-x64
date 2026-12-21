#include "simfields_native.h"
#include "driversave_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/SimSaveDriver.h"
#include <stdexcept>

namespace driversave {
using namespace gpg;
using namespace Moho;

struct Driver final : Counts, ISimSaveRequest {
    static inline std::int64_t time;
    CClientManagerImpl clients{1,1,false};
    CMarshaller send{clients};
    CSimDriver driver{send,Clock};
    SimSaveDriver queue;
    BinaryWriteArchive archive;
    Sim& sim;
    bool fail=false;
    static std::int64_t Clock() { return time; }

    Driver(FILE* f,Sim& world,Case d)
        : queue(driver,world,Clock),archive(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f)),
          sim(world) {
        time=d.Time();
        driver.mEpoch=d.Epoch();
        driver.mSignal=[&] { ++signals; };
    }
    WriteArchive& Writer() override {
        Check(!queue.FramePending()); // The request can acquire the command lock.
        ++writes;
        if (fail) throw std::runtime_error("failure");
        return archive;
    }
    void Complete(const SimSaveResult& status) override {
        Check(!queue.FramePending());
        result=status.success;
        Check(result ? status.error.empty():status.error=="failure");
        ++deliveries;
    }
    std::int64_t Last() { return queue.LastRelease(); }
    void Hold() { queue.Hold(); }
    void Release() { queue.Release(); }
    void Request() { queue.Request(*this); }
    void Acquire() { Check(&queue.AcquireSim()==&sim); }
    void Drop() { queue.ReleaseSim(); }
    bool Ready(U next,U available) {
        queue.SetPhase(SimSaveDriver::Idle);
        return queue.CheckAvailable(next,available);
    }
    void Phase(U phase) { queue.SetPhase(SimSaveDriver::Phase(phase)); }
    void Frame(bool pending) {
        queue.SetFramePending(pending);
        Check(queue.FramePending()==pending);
    }
    void Worker() {
        Check(queue.SavePending() && !queue.SavePending());
    }
    void Poll(bool synchronous) {
        queue.Poll(synchronous,[&] {
            Check(writes==1 && !deliveries && !queue.FramePending());
            ++steps;
        });
    }
};
struct Native : simfields::Host {
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Case d(i);
            simfields::World w(rules,d,false);
            w.Populate(d);
            simfields::Run(w.sim.mLua,d.Gate().c_str());
            Driver driver(f,w.sim,d);
            Exercise(driver,d);
            Check(driver.archive.mResets==1);
            simfields::Run(w.sim.mLua,d.Verify().c_str());
        }
        Sim sim;
        Driver failure(f,sim,Case(n));
        failure.fail=true;
        failure.Request();
        failure.Phase(3);
        Check(!failure.queue.SavePending());
        failure.Phase(1);
        Check(failure.queue.SavePending() && !failure.queue.SavePending());
        Check(failure.writes==1 && !failure.deliveries && failure.signals==1);
        failure.Poll(false);
        Check(failure.deliveries==1 && !failure.result);
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Case d(i);
            simfields::World w(rules,d,true);
            {
                BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
                archive_fields::Field(a,w.sim);
            }
            w.Validate(d);
        }
    }
};
} // namespace driversave

int main(int argc,char** argv) {
    Moho::SIM_RegisterArchive();
    gpg::SER_RunHelpers();
    Moho::DISK_SetFileSystem(std::make_unique<simfields::Files>());
    auto rc=anires::Run<driversave::Native>(argc>1?std::atoi(argv[1]):128,"driversave64.tmp");
    Moho::DISK_SetFileSystem({});
    return rc;
}
