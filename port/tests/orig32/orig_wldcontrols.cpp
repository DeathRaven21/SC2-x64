#include "console.h"
#include "script_state.h"
#include "../wldcontrols_fixture.h"

namespace wldcontrols {
static U& Word(U a) { return *reinterpret_cast<U*>(a); }
struct Original {
    static inline Case test{};
    script32::State vm;
    U view[0x568/4]{},armies[2]{},driver[0x70/4]{},marshaller[2]{};
    U slots[18]{},manager=P(slots);
    static int __thiscall Get(U) { return test.Speed(); }
    static void __thiscall Set(U,int rate) { Rate(rate); }
    static void __thiscall Broadcast(U,U* msg) {
        Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
    Original() {
        Check(!vm.Run(translate));
        Word(0x18ca654)=P(vm.wrapper);
        for (U i=0;i<6;++i) Call(0x108d230+64*i);
        for (U i=0;i<3;++i) Call(0x108d6c0+64*i);
        slots[13]=P(reinterpret_cast<void*>(Set));
        slots[15]=P(reinterpret_cast<void*>(Get));
        slots[17]=P(reinterpret_cast<void*>(Broadcast));
        Call(0x7f0970,{P(marshaller),P(&manager)});
        driver[0]=0x13808a4;
        driver[2]=P(&manager);
        driver[0x28/4]=P(marshaller);
        driver[0x60/4]=1;
        view[0x408/4]=P(armies);
    }
    ~Original() {
        Word(0x18ca654)=Word(0x18f0698)=Word(0x18ca63c)=0;
        for (U i=3;i;--i) Call(0x10be360+(i-1)*48);
        for (U i=6;i;--i) Call(0x10bdfd0+(i-1)*48);
        for (auto* name:names) Check(!console32::FindCommand(name));
    }
    void Describe(const char* name) {
        auto* cmd=console32::FindCommand(name);
        Check(cmd);
        Text(cmd->name);Text(cmd->help);
    }
    void Test(Case q) {
        test=q;
        Word(0x18ca63c)=q.World()?P(view):0;
        Word(0x18f0698)=q.Driver()?P(driver):0;
        view[0x4bc/4]=U(q.Replay())|(U(q.Restricted())<<16);
        view[0x4c0/4]=U(q.Focus());
        armies[0]=armies[1]=q.Active()?1:0;
        auto& checks=*reinterpret_cast<unsigned char*>(P(view)+0x531);
        auto& fraction=*reinterpret_cast<float*>(P(view)+0x47c);
        checks=bool(q.i&2);
        fraction=0.375f;
        view[0x474/4]=197;
        console32::ExecuteCommand(q.Command().c_str());
        if (q.Index()>=6) {
            Check(view[0x474/4]==197);
            View(fraction,checks);
        }
        Check(!vm.Top());
    }
};
} // namespace wldcontrols
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
    Call(0x417a30);
    Call(0x420030);
    int result;
    {
        console32::Handler output(0,[](unsigned,const char* text) { wldcontrols::Text(text); });
        output.Add();
        result=wldcontrols::Run<wldcontrols::Original>(argc,argv);
    }
    console32::FinishCommands();
    return result;
}
