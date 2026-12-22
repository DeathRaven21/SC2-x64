#include "async_network.h"
#include "../boardworker_fixture.h"

namespace boardworker {
using namespace asyncnetwork32;
struct Original {
    U storage[9]{};
    U self=P(storage);
    Original() {
        Check(Call(0xc56000,{},{self})==self);
        Check(Word(self)==0x13b2110 && Word(self+0x1c)==10);
    }
    ~Original() {
        Call(Word(Word(self)+20),{0,self},{0});
        Check(!liveEvents && !schedule.pending);
    }
    void Start() { Call(0xae4600,{0,0,0,0,self}); }
    void Stop() { Call(0xae47b0,{0,0,0,0,self}); }
    void Wait() {
        schedule.waitPump=true;
        Call(0xae46c0,{0,0,0,0,self});
        schedule.waitPump=false;
    }
    void Pump() { asyncnetwork32::Pump(); }
    void Reset() { Call(0xc57d90,{0,self}); }
    void Show() {
        Regs regs{0,0,0,0,self};
        State(Word(self+0x20),Call(0xc57e00,regs)&255,Call(0xc57e70,regs)&255,B(self+8));
    }
};
} // namespace boardworker
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    asyncnetwork32::Prepare();
    return boardworker::Run<boardworker::Original>(argc,argv);
}