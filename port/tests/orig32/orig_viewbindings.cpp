#include "view_owner.h"
#include "user_selection.h"
#include "../viewbindings_fixture.h"

namespace viewbindings {
static void __cdecl Command(const char* s) { std::printf(" [%s]",s); }
static U __cdecl Key(U key) { Check(key==306);return 0; }
struct Original : Probe {
    U form[0x60/4]{};
    orders32::Unit actor;
    U mesh[0x158/4]{};
    ~Original() {
        orders32::Detach(actor);
        Call(0x9c2560,{P(session)+0x4e4});
        Call(0x9ca220,{P(form)});
    }
    Original() {
        session[0x41c/4]=P(form);
        Call(0xa367c0,{},{P(form)});
        Call(0x9c5d40,{0,0,0,0,P(session)+0x4e4});
        HookJump(0x421000,reinterpret_cast<void*>(Command));
        HookJump(0x9a5820,reinterpret_cast<void*>(Key));
        Bind();
        Run("actor={}");
        actor.Init(48);
        orders32::Attach(vm,actor,"actor");
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
    }
    void Create(Plan p) {
        plan=p;
        Word(0x18ca540)=p.Pad();
        Word(0x151de08)=floats::Bits(p.LOD());
        Word(P(control)+0x148)=p.Head();
        Word(P(session)+0x524)=p.n&8?~0u:p.n;
        owner=0;
        Run(("i="+std::to_string(plan.n)).c_str());
    }
    void ClearHit() {
        Byte(P(session)+0x50c)=0;
        Word(P(session)+0x524)=plan.n&8?~0u:plan.n;
    }
    void Camera() {
        U address=Call(Slot(owner+0x158,5),{0,owner+0x158});
        auto& eye=*reinterpret_cast<camera32::Camera*>(address);
        eye.SetFPS(4.f/3.f);
        eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
        eye.SetViewport({21.25f,19},{640,480});
        Target t(plan.n);
        actor.data[0x2c/4]=t.visual?P(mesh):0;
        std::memcpy(actor.data+0x80/4,&t.position,12);
        std::memcpy(mesh+0x114/4,&t.box,12);
        for (U i=0;i<3;++i) {
            mesh[0x120/4+i*4]=floats::Bits(1.f);
            mesh[0x144/4+i]=floats::Bits(2.f);
        }
        Byte(P(mesh)+0x110)=1;
    }
    void Trace() {
        view=owner;
        Check(view && !vm.Top());
        std::printf(" %s",Result().c_str());
        for (auto* name:{"sx","sy","wx","wy","wz"}) {
            Call(0x46f8c0,{},{vm.Get(),P(name)});
            U nil=0;
            U value=Call(0x41af80,{},{vm.Get(),U(-1),P(&nil)});
            Check(!nil);
            Print(float(CallF(0xecad50,{},{value})));
            Call(0x426690,{},{vm.Get(),1});
        }
        U camera=Word(view+0x15c);
        for (U off:{0xba0,0xba4,0xb74,0xb78}) Print(Word(camera+off));
        Print(U(Byte(camera+0x10e4)));
        Probe::Trace();
        U bit=(plan.n>>2)&1;
        Byte(view+0x854)=bit;
        Call(0xc1d1c0,{view,bit});
        Call(0xc1d1d0,{view,1-bit});
        Call(0xc1d220,{view,bit});
        Byte(view+0x8b5)=Byte(camera+0x10e4)=0;
        Print(Call(0xc1d210,{view})&255);
        Call(0xc1d1f0,{view});
        Print(Call(0xc1d210,{view})&255);Print(U(Byte(camera+0x10e4)));
        Print(Call(0xc1d180,{view})&255);Print(Call(0xc1d1e0,{view})&255);
        Print(U(Byte(view+0x8b4)));Print(U(Byte(view+0x8b6)));
    }
};
static int Test(int argc,char** argv) {
    Setup();
    // 0x105501b unwinds the camera field at +0x15c if construction throws.
    U value=0,slots[]{P(reinterpret_cast<void*>(DeleteCamera))};
    Call(0xc2aff0,{P(&value)});
    U camera[]{P(slots),P(&value),0,0};
    value=camera[2]=P(camera);
    Call(0xc2aff0,{P(&value)});
    Check(camera[3]==1);
    Call(0x5e4070);
    orders32::RegisterUserUnit(false);
    for (U fn:{0x9809e0,0x1085c80,0xc2b680,0x10929b0,0x10929c0,0x10929e0}) Call(fn);
    for (U fn=0x1092a00;fn<=0x1092b50;fn+=16) Call(fn);
    {
        Original probe;
        RunTest(probe,argc>1?std::atoi(argv[1]):1024);
    }
    Finish();
    return 0;
}
} // namespace viewbindings

int main(int argc,char** argv) { return camregion::WithCamera(argc,argv,viewbindings::Test); }
