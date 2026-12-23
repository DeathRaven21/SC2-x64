#include "frontend_scene.h"
#include "script_state.h"
#include "../commandinput_fixture.h"

namespace commandinput {
using frontend32::Word;
using stats32::Text;
static void __thiscall Activate(U cap,Text* id) { Trial::Report('A',cap,id->c_str()); }
static void __stdcall Preview(U cap,Text* id) { Trial::Report('P',cap,id->c_str()); }
static Text& Name(int k) { return *reinterpret_cast<Text*>(0x18f3560+48*k); }
struct Original {
    script32::State vm;
    frontend32::Control widget;
    Original() {
        Check(!vm.Run(script));
        Call(0x46f8c0,{},{vm.Get(),P("orders")});
        Call(0x46f450,{0,0x18f3528},{P(vm.wrapper),~0u});
        Call(0x426690,{},{vm.Get(),1});
    }
    ~Original() { Call(0x41f710,{0,0x18f3528}); }
    std::string Test(Trial t) {
        for (int k=0;k<8;++k) {
            Word(0x18f355c+48*k)=t.Cap(k);
            stats32::Init(Name(k),t.Id(k).c_str());
        }
        U unit[0x720/4]{};
        unit[0x69c/4]=0x80000000u;
        auto& id=*reinterpret_cast<Text*>(unit+0x6a0/4);
        stats32::Init(id,t.UnitOrder().c_str());
        Text copy{};
        Check(Call(0xbc2820,{},{P(unit),P(&copy)})==P(&copy));
        Check(stats32::Take(id)==t.UnitOrder());
        stats32::Init(id,"changed");
        auto valueId=stats32::Take(copy);
        Check(stats32::Take(id)=="changed" && valueId==t.UnitOrder());
        Trial::Report('U',unit[0x69c/4],valueId.c_str());
        U e[28]{};
        e[0]=t.Type();
        e[0x38/4]=t.Button();
        Check(frontend32::Dispatch(0xbceeb0,widget,e,"controller button event argument"));
        Check(frontend32::Dispatch(0xbcf050,widget,e,"controller analog event argument"));
        for (int k=0;k<8;++k) Check(stats32::Take(Name(k))==t.Id(k));
        Text value{};
        Check(Call(0xbcb5e0,{},{P(&value),t.Command()})==P(&value));
        Check(!vm.Top());
        return stats32::Take(value);
    }
};
} // namespace commandinput
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xbc5da0,reinterpret_cast<void*>(commandinput::Activate));
    HookJump(0xbc64c0,reinterpret_cast<void*>(commandinput::Preview));
    return commandinput::Run<commandinput::Original>(argc,argv);
}
