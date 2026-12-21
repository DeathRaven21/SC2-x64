#include "build_progress.h"
#include "../propmaterial_fixture.h"

namespace materialprop {
struct World : Original {
    U obj[0x2f0/4]{},w=P(obj);
    U proxy=s+0xac8,blocks[8]{},page[8][4]{};
    explicit World(const Trial& q):Original(q) {
        Check(!vm.Run(callbacks));
        Call(0x4fb060,{},{w});unit32::SetupEntity(w);Word(w)=0x137bf74;
        scripttask32::Attach(vm,w,"wreck");
        Word(w+0x1a4)=s;
        for (U e:{w,t+8}) {
            Word(e+0xd4)=Bits(q.Current());
            Word(e+0x8c)=Bits(q.HP());Word(e+0x90)=Bits(q.Max());
        }
        for (U j=0;j<8;++j) blocks[j]=P(page[j]);
        Word(proxy)=P(&proxy);Word(proxy+0x10)=P(blocks);Word(proxy+0x14)=8;
    }
    ~World() { Call(0x4fb400,{},{w}); }
    void Step(const Trial& q) {
        Show(CallSSE(0x75e8e0,{0,t+8,0,0,0,0,0,0,Bits(q.Step())}));
        Show(Word(t+0xdc));
        Show(Bits(float(CallF(0x807430,{0,w},{Bits(q.Step())}))));
        Show(Word(w+0xd4));Show(Byte(w+0x2e4));Show(Byte(w+0x1a1));
        Show(Word(s+0xae8)!=s+0xae8);Show(Word(proxy+0x1c));
        if (Word(proxy+0x1c)) Check(page[0][0]==w);
    }
};
} // namespace materialprop
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int rc=materialprop::Cases<materialprop::World>(argc,argv);
    scripttask32::Finish();
    return rc;
}
