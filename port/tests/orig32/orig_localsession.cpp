#include "blueprint.h"
#include "client32.h"
#include "../localsession_fixture.h"

namespace localsession {
using bvser32::Word;
struct Original {
    script32::State vm;
    Original() { Check(Call64(0x519d60)==0); }
    static void __thiscall Speed(U,U client,int speed) {
        std::printf("s%u=%d ",Word(client+32),speed);
    }
    void Test(U i) {
        clients::ticks=Ticks(i);
        blueprint32::Run(vm,Script(i));
        U setup[5]{},launch=0;
        blueprint32::Get(P(vm.wrapper),setup,"setup");
        Check(Call(0xa823f0,{},{P(&launch),P(setup)})==P(&launch));
        blueprint32::Release(setup);
        U info=Word(launch+0x1c);
        Check(!Word(info+0x68) && !clients::Byte(info+0x88) && !Word(launch+0x30));
        Check(!(Word(launch+0x24)&0xffff00));
        U armies=(Word(info+0x4c)-Word(info+0x48))/32;
        for (U j=0;j<armies;++j) {
            U set=Word(info+0x48)+32*j;
            Check(Call(0x4012e0,{},{set})==1 && (Call(0x4045a0,{0,0,set})&255));
        }
        U mgr=Word(launch+0x28),client=Call(0x5db7a0,{0,mgr},{0});
        Check(Call(0x5db790,{0,mgr})==1 && client);
        // The PC client expects the host to receive speed events before
        // issuing requests. Keep the callback alive until session teardown.
        U handlers[6]{};
        handlers[3]=P((void*)Speed);
        U events=P(handlers);
        Call(0x5db7e0,{0,mgr},{P(&events)});
        std::printf("%d ",int(Call(0x5de690,{0,mgr})));
        for (int speed:{1,-2,0}) {
            Call(0x5de440,{0,mgr},{U(speed)});
            std::printf("%d ",int(Call(0x5de690,{0,mgr})));
        }
        Show(Word(info+0xb0),armies,clients::Byte(launch+0x24),clients::String(launch),clients::String(client+4));
        auto bytes=[](U p){ Bytes(std::string(clients::String(p),Word(p+20))); };
        bytes(info+0x28);
        bytes(info+0xc);
        for (U p=Word(info+0xa4);p<Word(info+0xa8);p+=28) bytes(p);
        Call(0xa75020,{P(&launch)});
        Check(!vm.Top());
    }
};
} // namespace localsession

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    clients::Init();
    return localsession::Run<localsession::Original>(argc,argv);
}
