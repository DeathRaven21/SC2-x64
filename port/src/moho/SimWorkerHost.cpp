#include "SimWorkerHost.h"
#include "CommandLine.h"
#include "MohoApp.h"
#include "TimeBar.h"
#include <algorithm>
#include <thread>

namespace Moho {
namespace {
class Worker final : public SimWorker {
public:
    explicit Worker(SimWorkerHost::Work work) : mThread(std::move(work)) {}
    ~Worker() override { Join(); }
    void Join() override {
        if (mThread.joinable()) mThread.join();
    }
private:
    std::thread mThread;
};

bool SupportsNuma(const SimWorkerVersion& os) {
    if (os.platform!=2) return false;
    if (os.major!=5) return os.major>=6;
    if (os.minor!=1) return os.minor==2;
    const auto pos=os.servicePack.find(L"Service Pack ");
    return pos==std::wstring::npos || os.servicePack[pos+13]>=L'2';
}
} // namespace

std::unique_ptr<SimWorker> SimWorkerHost::Launch(Work work) {
    return std::make_unique<Worker>(std::move(work));
}
bool SimWorkerHost::Option(const char* name) const { return mArguments.Find(name); }

void SimWorkerHost::ConfigureAffinity() {
    SimWorkerVersion version;
    if (!SystemVersion(version) || !SupportsNuma(version)) return;
    auto allowed=ProcessMask();
    const auto first=allowed&-allowed;
    const auto count=std::min(ProcessorCount(),256u);
    std::uint64_t mask=0;
    // Only the low 32 bits are tested, even though the original requests
    // a 64-bit NUMA node mask. Skip unavailable processors on sparse hosts.
    for (unsigned i=0;i<count;++i) {
        unsigned node;
        if (!ProcessorNode(i,node) || node==255 || !NodeMask(node,mask)) continue;
        mask&=allowed;
        if (mask&first) break;
        mask=0;
    }
    auto candidates=std::uint32_t(mask);
    if (Option("/NUMAbad")) candidates=allowed&~candidates;
    // The worker uses the second eligible processor.
    candidates&=candidates-1;
    if (candidates) PinThread(candidates&-candidates);
}
void SimWorkerHost::ConfigureSimThread() {
    if (Option("/NUMA")) ConfigureAffinity();
    mApp.FloatControl(0x20000,0x30000);
    NameThread("Sim");
    TimeBar::SetThreadColor(0xffff0000);
}
} // namespace Moho
