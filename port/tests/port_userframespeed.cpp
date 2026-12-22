#include "userframespeed_fixture.h"
#include "ClientManager.h"
#include "Console.h"
#include "SimDriver.h"
#include "UserFrameTiming.h"

namespace framespeed {
using namespace Moho;
struct Player {
    struct Manager : CClientManagerImpl {
        int speed=0;
        Manager() : CClientManagerImpl(0,0,false) {}
        int EffectiveGameSpeed() const override { return speed; }
    } manager;
    CMarshaller sink{manager};
    CSimDriver driver{sink};

    void Describe(const char* name) {
        auto* var=Console::Get().Find(name);
        Check(var!=nullptr);
        std::printf("%s [%s]\n",var->Name(),var->Help());
    }
    void Settings() {
        std::printf("%08x %08x %d\n",Bits(UserFrameTiming::skewBase),Bits(UserFrameTiming::skewMax),
                    int(UserFrameTiming::runFree));
    }
    void Set(const char* text) { Console::Get().Execute(text); }
    void Sample(Trial t) {
        manager.speed=t.Speed();
        auto* session=t.Session()?&driver:nullptr;
        float rate=UserFrameTiming::Rate(t.Speed(),t.Skew());
        float normal=UserFrameTiming::Rate(session);
        float delay=UserFrameTiming::Delay(session,t.Held(),t.Complete(),t.Fraction());
        std::printf("%08x %08x %08x\n",Bits(rate),Bits(normal),Bits(delay));
    }
};
} // namespace framespeed
int main(int argc,char** argv) { return framespeed::Run<framespeed::Player>(argc,argv); }
