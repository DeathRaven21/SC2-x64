#include "weapon_script.h"
#include "unit_runtime.h"
#include "attacker_types.h"
#include "blueprint.h"
#include "height_map.h"
#include "../attackerlua_fixture.h"

namespace attacklua {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
// An error makes a nonlocal exit. Keep the temporary LuaPlus handle
// outside the protected call so each failed receiver can release its copy.
static U wrapper,argument[5]{};
static int __cdecl Probe(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x69d360,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct Original {
    script32::State vm;
    unit32::Unit owner;
    unit32::Entity victim;
    attacker32::Attacker actor;
    weaponunit32::Weapon weapon;
    terrain32::Map heights{16,16};
    U map[0x1578/4]{P(&heights)},sim[0xb70/4]{},bp[0x3c0/4]{},queue[11]{};
    U u=owner.Obj(),e=victim.Obj(),a=actor.Obj(),w=weapon.Obj(),b=P(bp),slot=w;
    Original() {
        for (U f=Word(0x152933c);f;f=Word(f+16))
            Binding(reinterpret_cast<char*>(Word(f+4)),reinterpret_cast<char*>(Word(f+8)),
                    reinterpret_cast<char*>(Word(f+12)));
        for (U group:{0x1528284,0x1529338}) {
            Call(0x500e80,{group,0,0,0,0,P(vm.wrapper)});
            if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        }
        blueprint32::Run(vm,setup);
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        Call(0x4fb060,{},{e});unit32::SetupEntity(e);
        scripttask32::Attach(vm,u+8,"owner");
        scripttask32::Attach(vm,e,"victim");
        scripttask32::Attach(vm,a+12,"attacker");
        Word(u+0x1ac)=P(sim);Word(u+0x848)=a;Word(a+0x40)=u;
        Word(u+0x75c)=P(queue);Word(P(sim)+0x8d0)=P(map);
        Call(0x5aa410,{0,0,0,0,b+0x288});
        Word(b+0x84)=6;Word(b+0xc8)=Bits(180);Word(b+0x11c)=Bits(1.5f);
        Word(w+0x44)=P(sim);Word(w+0x48)=Word(w+0xa4)=b;Word(w+0x50)=a;
        Word(w+0x54)=u;Word(w+0x98)=~0u;Word(w+0xd0)=Bits(1);
    }
    void Step(const Sample& s) {
        Word(a+0x88)=7;
        blueprint32::Run(vm,s.CallScript("change"));
        if (s.Armed()) {
            Word(a+0x90)=P(&slot);Word(a+0x94)=Word(a+0x98)=P(&slot)+4;
        }
        Word(a+0x44)=s.Primary()?w:0;
        Word(w+0x94)=U(s.Index());Byte(w+0x10c)=s.Bit(2);
        Byte(b+0x130)=s.Bit(3);Byte(b+0x13c)=s.Bit(4);Byte(u+0x18c)=s.Bit(5);
        Word(w+0xc4)=Bits(s.Radius());Word(w+0xc8)=Bits(1);Word(w+0xcc)=Bits(s.Radius()*s.Radius());
        Word(w+0x7c)=s.Bit(6)?127:0;
        Word(w+0x5c)=s.Bit(7)?2:0;Word(w+0x68)=Bits(3);Word(w+0x70)=Bits(5);
        blueprint32::Run(vm,s.CallScript("query"));
        Show(blueprint32::Result(vm),Word(a+0x68),Word(a+0x88),Word(u+0x78c)==e+4,Byte(u+0x9b2));
        Word(a+0x90)=Word(a+0x94)=Word(a+0x98)=Word(a+0x44)=0;
        Call(0x664000,{u+0x78c,0});Byte(u+0x9b2)=0;
        Check(!Word(e+4) && !vm.Top());
    }
    void Errors() {
        Call(0x4fb400,{},{u+8});
        wrapper=P(vm.wrapper);
        U callback[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Probe)),0};
        Call(0x501450,{0,P(callback)},{wrapper});
        blueprint32::Run(vm,"result=''");
        for (auto* s:{"bad(probe,{})","bad(probe,victim)","bad(probe,owner)"}) {
            blueprint32::Run(vm,s);
            blueprint32::Release(argument);
        }
        std::printf("[%s]\n",blueprint32::Result(vm).c_str());
    }
    ~Original() {
        Call(0x5a7c20,{b+0x288});
        Call(0x4fb400,{},{e});
    }
};

static void Prepare() {
    weaponvm::Prepare();
    unit32::RegisterUnits(false);
    attacker32::RegisterTypes();
    for (U f:{0x1066540,0x1066630,0x106fe10,0x106fe30,0x106fe70,0x106fe90,
              0x106fed0,0x106fda0,0x106fbf0}) Call(f);
    for (U f=0x106fc10;f<=0x106fd10;f+=16) Call(f);
    Call(0x107fdf0);Call(0xb661b0);
}
} // namespace attacklua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    attacklua::Prepare();
    int rc=attacklua::Run<attacklua::Original>(argc>1 ? std::atoi(argv[1]) : 512);
    attacker32::ReleaseTypes();
    weaponvm::Finish();
    return rc;
}
