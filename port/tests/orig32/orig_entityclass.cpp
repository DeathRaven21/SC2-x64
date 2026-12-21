#include "entity_class_world.h"

namespace entityclass {
struct Original : World {
    U blueprint[0x900/4]{},bp=P(blueprint);
    Original() { Check(!vm.Run(setup)); }
    void Run(const Sample& s) {
        Check(!vm.Run(s.Start().c_str()));
        constexpr U methods[]{0x135aef0,0x13544b8,0x13548ac,0x1351ed0};
        Word(bp)=methods[s.kind];
        SetText(bp+8,s.name);
        SetText(bp+0x24,"alive");
        SetText(bp+0x40,s.source);
        SetText(bp+0x70,s.path);
        SetText(bp+0x8c,s.cls);
        Word(bp+0xa8)=1;
        Word(bp+0xac)=s.kind;
        Word(bp+0xb0)=Word(bp+0xb4)=Word(bp+0xb8)=floats::Bits(2);
        unit32::Entity raw;
        U e=raw.Obj(),id=Allocate(0x10000000);
        Check(Call(0x75d750,{0,0,0,0,0,sim},{e,bp,id,0x800})==e);
        Check(Find(id)==e && Word(e+0x1d4) && Word(e+0x194)==bp);
        std::printf("%d:%s:",vm.Top(),Text(e+0x288));
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        bool attached=Word(e+0x24)==5;
        if (attached) Call(0x6381f0,{},{e,P("Probe")});
        Check(!vm.Top());
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("%u[%s]",U(attached),reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Call(0x75e140,{0,e});
        Call(0x408ec0,{0,stage});
        Check(!Find(id));
        for (U off:{8,0x24,0x40,0x70,0x8c}) Call(0x4034a0,{0,bp+off});
    }
};
} // namespace entityclass
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    entityclass::Prepare();
    int rc=entityclass::Cases<entityclass::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
