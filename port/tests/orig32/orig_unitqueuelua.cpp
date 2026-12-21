#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "unit_command.h"
#include "../unitqueuelua_fixture.h"

namespace unitqueuelua {
using namespace aibrain32;
static void __cdecl Debug(const char* format,const char* value) {
    std::printf(format,value);
}
static void Id(U bp,const char* id) {
    auto n=U(std::strlen(id));
    if (n<16) std::strcpy(reinterpret_cast<char*>(bp+12),id);
    else Word(bp+12)=P(id);
    Word(bp+0x1c)=n;
    Word(bp+0x20)=n<16 ? 15:n;
}
struct Original {
    script32::State vm;
    rules32::Rules rules{0x3c};
    unit32::Unit actor;
    U commands[capacity][0x180/4]{},queue[11]{},links[capacity][2]{};
    U actorBp[0x900/4]{},buildBp[0x900/4]{};
    Original() {
        Describe();
        Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"unit_methods");
        blueprint32::Release(table);
        blueprint32::Run(vm,init);
        Call(0x4fb060,{},{actor.Entity()});
        unit32::SetupEntity(actor.Entity(),true);
        scripttask32::Attach(vm,actor.Entity(),"actor");
        Word(actor.Obj()+0x19c)=P(actorBp);
        for (U i=0;i<capacity;++i) {
            auto c=P(commands[i]);
            Call(0x4fb060,{},{c});
            Word(c)=0x137b770;
            auto name="cmd"+std::to_string(i+1);
            scripttask32::Attach(vm,c,name.c_str());
        }
        PutCategory(vm,rules,"allowed",{0,71});
        PutCategory(vm,rules,"otherMask",{145});
        queue[4]=P(links);
    }
    ~Original() {
        Call(0x4fb400,{},{actor.Entity()});
        for (auto& cmd:commands) Call(0x4fb400,{},{P(cmd)});
    }
    void Play(const Trial& t) {
        Id(P(actorBp),t.unitName);
        Id(P(buildBp),t.buildName);
        Word(actor.Obj()+0x85c)=t.builder ? P(queue):0;
        Word(P(buildBp)+0x5c)=t.ordinal;
        Word(actor.Obj()+0x75c)=t.present ? P(queue):0;
        queue[5]=P(links+t.size);
        for (U j=0;j<t.size;++j) {
            U c=P(commands[(j+t.offset)%capacity]);
            links[j][0]=c+4;
            Word(c+0x98)=t.types[j];
            Word(c+0x5c)=P(buildBp);
            Word(c+0xe4)=t.remaining[j];
            Word(c+0x124)=2;
            std::memcpy(reinterpret_cast<void*>(c+0x130),t.positions[j],12);
            std::memcpy(reinterpret_cast<void*>(c+0xa4),t.positions[j]+3,12);
        }
        blueprint32::Run(vm,"sample()");
        std::puts(Result(vm).c_str());
        for (auto& cmd:commands) Check(!Word(P(cmd)+4));
    }
};
} // namespace unitqueuelua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    cmd32::RegisterCommand();
    for (unsigned f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,
                     0xb661b0,0x5046e0,0x1066630,0x10783e0,0x1070280,
                     0x107b4e0,0x107b4f0,0x107bad0,0x107bae0,0x107baf0,0x107bb00}) Call(f);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(unitqueuelua::Debug));
    return unitqueuelua::Run<unitqueuelua::Original>(argc,argv);
}
