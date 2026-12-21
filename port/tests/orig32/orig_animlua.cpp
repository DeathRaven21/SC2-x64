#include "animcontrol.h"
#include "anipose.h"
#include "script_task.h"
#include "unit_references.h"
#include "blueprint.h"
#include "../animlua_fixture.h"

namespace animlua {
using bvser32::Word;
struct Original {
    static void Setup() {
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        scripttask32::Setup();
        scm32::Prepare();
        unit32::RegisterUnits(false,false);
        HookJump(0x5dabf0,reinterpret_cast<void*>(Clip));
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x638f90,0x71b1c0}) Call(f);
        unit32::RegisterReferences();
        Call(0xb661b0);
        for (U f:{0x10756c0,0x1075740,0x1075750,0x1075760,0x1075770,0x107fdf0}) Call(f);
        U prior=Word(0x152933c);
        Call(0x1075840);
        Call(0x1075860);
        for (U f=0x1075920;f<0x1075a10;f+=16) Call(f);
        for (U f=Word(0x152933c);f!=prior;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
    }
    static void Done() {
        anim32::Finish();
        unit32::FinishReferences();
        scripttask32::Finish();
    }
    static inline U current=0;
    static U __cdecl Clip(U out,const char* name) {
        Word(out)=std::strcmp(name,"clip.sca") ? 0:current;
        Word(out+4)=0;
        return out;
    }
    struct Rules {
        U vtable=P(methods),methods[48]{},raw[50]{},empty[50]{};
        static U __thiscall FindRaw(Rules* self,U id) {
            auto* name=reinterpret_cast<const char*>(id+4);
            return !std::strcmp(name,"raw") ? P(self->raw):!std::strcmp(name,"empty") ? P(self->empty):0;
        }
        static void Text(U* p,const char* s) {
            p[6]=15;
            Call(0x405770,{0,P(p)},{P(s),U(std::strlen(s))});
        }
        Rules() {
            methods[0xa4/4]=P(reinterpret_cast<void*>(FindRaw));
            Text(raw+2,"clip");Text(raw+24,"clip.sca");
            Text(empty+2,"empty");Text(empty+24,"missing.sca");
            raw[49]=floats::Bits(.2f);
        }
    } rules;
    script32::State vm;
    anim32::Mesh mesh{"unit.scm"};
    anim32::Clip clip{"clip.sca"};
    pose32::Pose pose{mesh,1};
    unit32::Unit unit;
    U sim[0xb70/4]{},actor[6]{pose.p,0,0,0,P(actor)+16,P(actor)+16},bp[0x800/4]{},previous=0;
    explicit Original(U k) {
        U obj=unit.Obj(),entity=unit.Entity();
        Call(0x795830,{obj});
        Word(obj)=0x13759e4;
        Call(0x4fb060,{},{entity});
        unit32::SetupEntity(entity,true);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(P(sim)+0x8cc)=P(&rules);
        Word(obj+0x1ac)=P(sim);
        Word(obj+0x82c)=P(actor);
        Word(obj+0x19c)=P(bp);
        Word(P(bp)+0x760)=floats::Bits(4.f);
        Word(obj+0xa0)=floats::Bits(1.f);
        current=clip.p;
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,"unit={}");
        scripttask32::Attach(vm,entity,"unit");
        blueprint32::Run(vm,run);
        blueprint32::Run(vm,"sample("+std::to_string(k)+")");
    }
    void Trace(U bones) {
        Check(actor[4]==actor[5] && actor[4]!=P(actor)+16);
        U p=actor[4]-0x44;
        for (U i:{0xc8,0xce,0xcb,0xcc,0xcd}) Show(*reinterpret_cast<unsigned char*>(p+i));
        Show(Word(p+0xbc));Show(Word(p+0xb8));
        for (U i=0;i<bones;++i)
            std::putchar((Word(Word(p+0x90)+i/32*4)>>(i%32))&1 ? '1':'0');
    }
    void Finish() {
        blueprint32::Run(vm,"finish()");
        blueprint32::Run(vm,"destroy()");
        std::printf(" %s",blueprint32::Result(vm).c_str());
        Check(actor[4]==P(actor)+16 && actor[5]==actor[4]);
        Call(0xecd720,{},{vm.Get(),previous});
        Call(0x795840,{0,unit.Obj()});
        Call(0x4fb400,{},{unit.Entity()});
        current=0;
    }
};
} // namespace animlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return animlua::Cases<animlua::Original>(argc,argv);
}
