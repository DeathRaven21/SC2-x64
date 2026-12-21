#include "entity_spawn.h"
#include "blueprint.h"
#include "../bliplua_fixture.h"

namespace bliplua {
using bvser32::Word;
// Root the argument outside the x86 longjmp that signals a Lua error.
// The compact host does not unwind a callback's local LuaObjects.
static U wrapper,argument[5]{};
static int __cdecl Probe(U) {
    if (argument[0]) blueprint32::Release(argument);
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x686cb0,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct Original {
    script32::State vm;
    unit32::Unit src;
    U data[0xc00/4]{},army[2][16]{},sides[2]{P(army),P(army+1)};
    U blip[0x768/4]{},records[2][13]{},bp[32]{},b=P(blip);
    Original() {
        for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d0c,P(table)});
        blueprint32::Set(vm.Get(),table,"entities");
        blueprint32::Release(table);
        Word(Word(vm.Get())+0x22c)=P(data);
        Word(P(data)+0x938)=P(sides);Word(P(data)+0x93c)=P(sides+2);
        spawn32::SetText(sides[0]+0xc,"FIRST");
        spawn32::SetText(sides[1]+0xc,"SECOND");
        wrapper=P(vm.wrapper);
        U fn[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Probe)),0};
        Call(0x501450,{0,P(fn)},{wrapper});
        blueprint32::Run(vm,setup);
        Call(0x4fb060,{},{b});Word(b)=0x136715c;
        Call(0x4fb060,{},{src.Entity()});unit32::SetupEntity(src.Entity(),true);
        scripttask32::Attach(vm,src.Entity(),"source");
        scripttask32::Attach(vm,b,"contact");
        U old[13]{};
        Call(0x4fb060,{},{P(old)});
        scripttask32::Attach(vm,P(old),"expired");
        Call(0x4fb400,{},{P(old)});
        Word(b+0x194)=P(bp);
        Word(b+0x75c)=P(records);Word(b+0x760)=Word(b+0x764)=P(records+2);
    }
    std::string Test(Trial q) {
        for (U i=0;i<2;++i) {
            army[i][2]=q.Index(i);
            records[i][0]=q.Visible(i);
            records[i][1]=q.Flags(i);
        }
        Word(b+0x2cc)=q.Attached()?src.Obj()+4:0;
        Word(P(bp)+0x5c)=q.Ordinal();
        blueprint32::Run(vm,q.Program().c_str());
        return blueprint32::Result(vm);
    }
    ~Original() {
        if (argument[0]) blueprint32::Release(argument);
        Call(0x4fb400,{},{b});Call(0x4fb400,{},{src.Entity()});
        for (auto a:sides) Call(0x4034a0,{0,a+0xc});
    }
};
} // namespace bliplua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    reftest::Register();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    Call(0x10671e0);
    unit32::RegisterUnits(false);
    for (unsigned f:{0x106f210,0x106f4e0,0x106f500,0x106f1d0,0x106f1f0}) Call(f);
    for (unsigned f=0x106f3c0;f<=0x106f440;f+=16) Call(f);
    Call(0x107fdf0);Call(0xb661b0);
    int rc=bliplua::Run<bliplua::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
