#include "blueprint.h"
#include "../uiframes_fixture.h"

namespace uiframes {
using bvser32::Word;
struct Original {
    static inline Original* current=nullptr;
    script32::State vm,foreign;
    U controller[16]{},cv[9]{},app[1]{},av[18]{},session[16]{};
    U slots[10]{},frames[3][16]{};
    U checks=0;
    bool ready=false;
    static bool __thiscall Ready(U* self) {
        Check(self==current->controller);
        ++current->checks;
        return current->ready;
    }
    static void __thiscall ClearHead(U* self,int head) {
        Check(self==current->controller);
        Clear(head);
    }
    static void __thiscall ExitApp(U* self) {
        Check(self==current->app);
        Exit();
    }
    static U __thiscall ExitGame(U self,int reason,bool now) {
        Check(self==0x18f2060);
        Quit(reason,now);
        return 27;
    }
    Original() {
        current=this;
        Word(0x18ca5d0)=P(controller);
        Word(0x157841c)=P(app);
        Word(0x18ca63c)=P(session);
        controller[0]=P(cv);
        controller[2]=P(slots);
        app[0]=P(av);
        cv[3]=P(reinterpret_cast<void*>(Ready));
        cv[8]=P(reinterpret_cast<void*>(ClearHead));
        av[17]=P(reinterpret_cast<void*>(ExitApp));
        HookJump(0xaf0080,reinterpret_cast<void*>(ExitGame));
        for (U f:{0x1066560,0x108b1d0,0x108b1e0,0x108b1f0,0x108b200,0x108b210,0x108b220}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        blueprint32::Run(vm,setup);
        blueprint32::Run(foreign,setup);
        blueprint32::Get(P(vm.wrapper),frames[0]+8,"first");
        blueprint32::Get(P(vm.wrapper),frames[1]+8,"second");
        blueprint32::Get(P(foreign.wrapper),frames[2]+8,"first");
    }
    ~Original() {
        for (auto& f:frames) blueprint32::Release(f+8);
        Word(0x18ca5d0)=Word(0x157841c)=Word(0x18ca630)=Word(0x18ca63c)=0;
        current=nullptr;
    }
    void Run(Trial t) {
        checks=0;
        ready=t.Ready();
        Word(0x18ca630)=t.Phase();
        session[14]=t.Restart()?P(app):0;
        for (U i=0;i<t.Count();++i)
            slots[i*2]=t.Slot(i)<3?P(frames[t.Slot(i)]):0;
        controller[3]=P(slots+2*t.Count());
        blueprint32::Run(vm,script);
        Check(!foreign.Top());
        std::printf(" %u %d %s\n",checks,Word(0x18ca630),blueprint32::Result(vm).c_str());
    }
};
} // namespace uiframes
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uiframes::Cases<uiframes::Original>(argc,argv);
}
