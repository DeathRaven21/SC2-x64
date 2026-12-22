#include "driverthread_fixture.h"
#include "driver_app.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/SimWorkerHost.h"
#include "../src/moho/TimeBar.h"

namespace driverthread {
using namespace Moho;
struct Native final : Script, drivertest::App {
    void FloatControl(U value,U mask) override { Precision(value,mask); }
    struct Host final : SimWorkerHost {
        Native& test;
        Host(Native& d,const CommandLine& args) : SimWorkerHost(d,args),test(d) {}
        bool SystemVersion(SimWorkerVersion& os) override {
            const wchar_t* service;
            bool ok=test.Version(os.platform,os.major,os.minor,service);
            os.servicePack=service;
            return ok;
        }
        U ProcessMask() override { return test.Allowed(); }
        U ProcessorCount() override { return test.Count(); }
        bool ProcessorNode(unsigned i,unsigned& node) override { node=test.Node(i);return true; }
        bool NodeMask(unsigned node,std::uint64_t& mask) override { return test.Mask(node,mask); }
        void PinThread(U bit) override { test.Pin(bit); }
        void NameThread(const char* name) override { test.Name(name); }
    };
    void Run() {
        const char* args[]{"fixture",Numa()?"/numa":"",Other()?"/numabad":""};
        CommandLine line(3,args);
        Host host(*this,line);
        U color=0;
        auto thread=host.Launch([&] {
            host.ConfigureSimThread();
            color=TimeBar::Thread().color;
        });
        thread->Join();
        Color(color);
    }
};
} // namespace driverthread
int main(int argc,char** argv) { return driverthread::Cases<driverthread::Native>(argc,argv); }
