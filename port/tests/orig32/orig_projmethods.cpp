#include "blueprint.h"
#include "projectile_world.h"
#include "../projmethods_fixture.h"

namespace projmethods {
using namespace spawn32;
struct Rules {
    U entries[19]{},vt=P(entries),bp;
    static U __thiscall Lookup(U* obj,U name) {
        return !std::strcmp(Text(name),"shot")?obj[1]:0;
    }
    explicit Rules(U p) : bp(p) { entries[18]=P(reinterpret_cast<void*>(&Lookup)); }
};

struct Driver : OriginalWorld {
    Rules rules{bp};
    U e=P(parent),previous;
    Driver() {
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),sim});
        Word(sim+0x8cc)=P(&rules.vt);
        for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U methods[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d9c,P(methods)});
        blueprint32::Set(vm.Get(),methods,"methods");
        blueprint32::Release(methods);
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d0c,P(methods)});
        blueprint32::Set(vm.Get(),methods,"entities");
        blueprint32::Release(methods);
        blueprint32::Run(vm,setup);
        auto attach=[&](U p,const char* name,bool projectile) {
            Call(0x4fb060,{},{p});
            unit32::SetupEntity(p);
            if (projectile) Word(p)=0x13747f4;
            scripttask32::Attach(vm,p,name);
        };
        Word(e+0x1a4)=sim;Word(e+0x194)=bp;
        attach(e,"shot",true);attach(launcher.Obj(),"source",false);attach(target.Obj(),"target",false);
        U other[0x3d8/4]{};
        attach(P(other),"expired",true);
        Call(0x4fb400,{},{P(other)});
    }
    ~Driver() {
        Call(0x664000,{e+0x368,0});Call(0x664000,{e+0x3b8,0});
        for (U p:{e,launcher.Obj(),target.Obj()}) Call(0x4fb400,{},{p});
        Call(0xecd720,{},{vm.Get(),previous});
    }
    void Step(Sample v) {
        LaunchRanges(v);
        v.follow=false;Configure(v);
        Word(e+0x1a8)=v.army<2?armies[v.army]:0;Word(e+0x190)=0x1522+v.index;
        auto put=[&](U off,const float* addr,int count=3) {
            std::memcpy(reinterpret_cast<void*>(e+off),addr,4*count);
        };
        Word(launcher.Obj()+0x194)=bp;
        Word(launcher.Obj()+0x1a8)=Word(e+0x1a8);
        for (U off:{0x98,0x1ac}) std::memcpy(reinterpret_cast<void*>(launcher.Obj()+off),v.pose,28);
        put(0x98,v.pose,7);put(0xc4,v.prev);Word(e+0xd0)=Bits(.25f);
        Word(e+0x2d0)=Bits(7);Word(e+0x2d4)=Bits(11);Word(e+0x2d8)=Bits(8);
        put(0x318,v.origin);
        Word(e+0x338)=Bits(v.damage);Word(e+0x33c)=Bits(v.radius);SetText(e+0x370,v.type);
        Call(0x664000,{e+0x368,v.launcher?launcher.Obj():0});
        Word(e+0x3b4)=v.kind==3?1:v.kind;
        Call(0x664000,{e+0x3b8,v.kind==1?target.Obj():0});
        Word(e+0x3cc)=U(-1);Word(e+0x3d0)=v.mobile;put(0x3c0,v.goal);
        std::memcpy(reinterpret_cast<void*>(target.Obj()+0xa8),v.goal,12);
        *reinterpret_cast<unsigned char*>(e+0x3ae)=v.flags[6];
        for (float seconds:{0.f,.05f,.15f,-.25f,-.35f,1.e9f,v.damage}) {
            Regs r{e};
            r.xmm0=Bits(seconds);
            Call(0x78cc50,r);
            Show(Word(e+0x350));
        }
        blueprint32::Run(vm,Command(v.index));
        std::printf("[%s]",blueprint32::Result(vm).c_str());
        for (U off:{0x2d0,0x300,0x30c,0x318}) Poses(&Word(e+off),3);
        for (U off:{0x338,0x33c,0x340,0x348,0x34c,0x350}) Show(Word(e+off));
        Poses(&Word(e+0x394),4);
        U flags=0;
        for (U j=0;j<13;++j) flags|=(Word(e+0x3a4+j)&255)<<j;
        Show(flags);Show(Word(e+0x3b4));Show(!!Word(e+0x3b8));Poses(&Word(e+0x3c0),3);
        Show(Word(e+0x3cc));Show(Word(e+0x3d0)&255);Show(stream[624]);
        {
            Check(Word(head)!=head);
            U c=Word(head)-0x60,id=Word(c+0x190);
            Check(Find(id)==c && Word(c+0x390)==bp && !std::strcmp(Text(c+0x370),v.index%7==0?v.type:"Normal"));
            Show(id);Poses(&Word(c+0x1ac),7);Poses(&Word(c+0x318),3);
            Show(Word(c+0x338));Show(Word(c+0x33c));Show(Word(c+0x3a4)&255);
            Word(sim+0xae0)=Word(sim+0xae4)=0;
            Call(0x760110,{0,c});
            Call(0x76ce40,{},{db});
            Call(0x408ec0,{0,stage});
            Check(!Find(id));
        }
        Check(!vm.Top() && Word(head)==head);
        blueprint32::Run(vm,Beam(v.index));
        for (U off:{0x98,0xb4,0x1ac}) Poses(&Word(e+off),7);
        Poses(&Word(e+0x318),3);
        Check(Word(head)==e+0x60 && Word(head+4)==e+0x60);
        Word(head)=Word(head+4)=head;
        Word(e+0x60)=Word(e+0x64)=e+0x60;
        Call(0x4034a0,{0,e+0x370});
    }
};
} // namespace projmethods

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    entityclass::Prepare(true);
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    using namespace spawn32;
    unit32::RegisterUnits(false,true,false);
    for (U f:{0x10671e0,0x1079620,0xb661b0}) Call(f);
    Call(0x1098220); // identity quaternion used for an all-zero launch direction
    Call(0x1078400);Call(0x1078410);
    for (U f=0x10797e0;f<0x10799f0;f+=16) Call(f);
    Call(0x107fdf0);
    Call(0x1080220);
    int rc=projlaunch::Cases<projmethods::Driver>(argc,argv);
    weaponvm::Finish();
    return rc;
}