#include "blueprint.h"
#include "console_output.h"
#include "../wldclient_fixture.h"

namespace wldclient {
using bvser32::Word;
static void __stdcall Forward(U id,U* bytes) {
    Payload(id,reinterpret_cast<const char*>(bytes[2]),bytes[3]-bytes[2]);
}
struct Original {
    U controller[16]{};
    script32::State vm;
    console32::Handler handler{0,Printed};
    Original() {
        Word(0x18ca5d0)=P(controller);
        Word(0x18ca654)=controller[12]=P(vm.wrapper);
        HookJump(0xaf1020,reinterpret_cast<void*>(Forward));
        handler.Add();
        blueprint32::Run(vm,script);
    }
    ~Original() {
        Word(0x18ca5d0)=Word(0x18ca654)=Word(0x18f0698)=0;
        Call(0xa80f50);
    }
    void Begin(bool active) {
        Word(0x18f0698)=active?P(this):0;
        blueprint32::Run(vm,"prefix='posted'; result=''");
    }
    void Post(Trial t) {
        U self=0x152ad98;
        Call(t.UseBase()?0xa80f60:0xa80f40);
        Check(Word(self)==(t.UseBase()?0x139d8ec:0x139d908));
        U client[10]{},wait[8]{};
        auto name=t.Name(),bytes=t.Bytes();
        auto* nick=new (client+1) reftest::Text;
        nick->assign(name.c_str(),name.size());
        client[8]=t.Index();
        client[9]=t.Id();
        U data[]={0,0,P(bytes.data()),P(bytes.data()+bytes.size())};
        console32::otherThread=t.Worker();
        auto slot=[=](U n) { return Word(Word(self)+4*n); };
        Call(slot(0),{0,self},{P(client)});
        Call(slot(1),{0,self},{P(client),P(client)});
        Call(slot(2),{0,self},{P(client),P(data)});
        Call(slot(3),{0,self},{P(client),U(t.Speed())});
        Call(slot(4),{0,self},{P(wait)});
        Call(slot(5),{0,self});
        console32::otherThread=false;
        Check(console32::pending.size()==(!t.UseBase()?2u:0u));
        // The first eight words have the same inline nickname layout as
        // the copied disconnect operation during exception cleanup.
        Call(0xa80f10,{0,0,0,0,P(client)});
        Check(!nick->size && nick->capacity==15 && !nick->small[0]);
        nick->~Text();
    }
    void Drain(bool active) {
        Word(0x18f0698)=active?P(this):0;
        blueprint32::Run(vm,"prefix='drained'");
        console32::DrainOutput();
    }
    std::string Result() { Check(!vm.Top()); return blueprint32::Result(vm); }
};
} // namespace wldclient

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    console32::PrepareOutput();
    Call(0x417a30);
    int result=wldclient::Run<wldclient::Original>(argc,argv);
    Call(0x420000);
    return result;
}
