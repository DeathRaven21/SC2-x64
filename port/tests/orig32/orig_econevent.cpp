#include "script_task.h"
#include "unit_runtime.h"
#include "../econevent_fixture.h"

namespace econevent {
using bvser32::Word;
struct Army {
    U* vt;
    U raw[33]{};
    static U __thiscall Economy(Army* self) { return P(self->raw); }
    Army() {
        static U methods[10]{};
        methods[9]=P(reinterpret_cast<void*>(Economy));vt=methods;
        Check(Call(0x8a2f60,{P(raw)})==P(raw));
    }
    ~Army() { Call(0x8a31b0,{0,P(raw)}); }
};
struct Original {
    script32::State vm;
    U L=vm.Get();
    Army army;
    unit32::Unit unit;
    scripttask32::Stage stage;
    U thread[7]{},sim[0xac0/4]{},storage[0x80/4]{},event=P(storage),u=unit.Obj(),queue=P(army.raw)+0x7c;
    Original(const Trial& t) {
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Check(!vm.Run(script));
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        scripttask32::Attach(vm,unit.Entity(),"unit");
        Word(u+0x1ac)=P(sim);Word(u+0x1b0)=P(&army);sim[0x8dc/4]=P(vm.wrapper);
        U blank[0x80/4]{};
        Call(0x8a6d40,{0,0,0,0,P(blank)});
        Check(!(blank[1]&255) && !blank[0x60/4] && !blank[0x50/4] && !blank[0x78/4]);
        blank[0x50/4]=u;
        Call(0x8a6e30,{},{P(blank)});
        Call(bvser32::Slot(P(blank),0),{0,P(blank)},{0});
        // The constructor consumes its by-value argument. Keep a second
        // reference ahead of it so registration inside the callee leaves
        // both supplied link fields valid on the thunk's copied stack.
        U arg[5]{},keep[5]{};
        Call(0x46f8c0,{},{L,P(t.mode==1 ? "progress":"absent")});
        Call(0x46f450,{0,P(arg)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{L,1});
        Call(0x4239a0,{0,P(keep)},{P(arg)});
        Check(arg[4]==P(keep));
        Check(Call(0x8a6ad0,{0,u},{event,Bits(t.energy),Bits(t.mass),Bits(t.seconds),
                                   arg[0],arg[1],arg[2],arg[3],arg[4]})==event);
        Call(0x422870,{0,P(keep)});
        Call(0x4084e0,{0,0,0,0,0,P(stage.data)},{P(thread)});
        Check(Call(0x406ba0,{P(thread),0,0,0,0,event})!=0);
    }
    void State() {
        Show(Word(event+0x78));Show(Word(event+0x7c));Show(Word(event+4)&255);Show(thread[6]&255);
        U r=Word(event+0x60);
        Show(r!=0);
        for (U j=0;j<3;++j) {
            Show(Word(event+0x54+4*j));
            if (r) {Show(Word(r+8+4*j));Show(Word(r+0x14+4*j));}
            Show(Word(u+0x3b4+4*j));Show(Word(u+0x3c0+4*j));
        }
        Show(Word(queue)==queue);
    }
    void Tick(U mode) {
        if (U p=Word(event+0x60)) {
            auto v=reinterpret_cast<float*>(p+0x14);
            std::memcpy(v,storage+0x54/4,12);
            if (mode<2) v[mode]-=.125f;
            if (mode==3) {v[0]+=1;v[1]+=2;}
            v[2]=.25f;
        }
        Call(0x8a6e30,{},{event});
    }
    void Drop() {
        Call(0x8a6d90,{0,0,0,0,event});
        Call(0x408570,{},{P(thread)});
        Check(Word(queue)==queue);
        for (U j=0;j<3;++j) Show(Word(u+0x3c0+4*j));
        Call(0x46f8c0,{},{L,P("log")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Call(0x4fb400,{},{unit.Entity()});
    }
};
} // namespace econevent
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    Call(0x1080e70);
    int rc=econevent::Run<econevent::Original>(argc,argv);
    scripttask32::Finish();
    return rc;
}
