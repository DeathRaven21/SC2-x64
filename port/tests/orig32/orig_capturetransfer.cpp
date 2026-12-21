#include "transfer_lua.h"
#include "../capturetransfer_fixture.h"

namespace completion {
struct World : transferlua::Original {
    U u=guards[0].Obj();
    explicit World(const Session& q,const std::string& members):transferlua::Original(q) {
        Category("transportation",0);
        blueprint32::Run(vm,q.Program(members).c_str());
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        scripttask32::Attach(vm,u+8,"captor");
        Word(u+0x1b0)=dest;Word(u+0x75c)=P(queue);
        Word(u+0xa0)=Bits(1);Word(u+0xb0)=Bits(17);Word(u+0xb4)=Bits(2);Word(u+0xb8)=Bits(16);
        Word(u+0x154)=1;Word(u+0x70c)=Bits(4);
        Word(P(bp[2])+0x50c)=Bits(q.Rate());
        Word(P(bp[0])+0x504)=Bits(q.Time());Word(P(bp[0])+0x510)=Bits(.75f);
        Word(b+0x1ec)=Word(b+0x1e8);
        Word(b+0x154)=1;Byte(b+0x18d)=Byte(b+0x1a9)=0;
        Word(b+0x198)=n+0xc0000001u;
        parent.unit=u;
        Word(P(command)+0x124)=1;
        Call(0x664000,{P(command)+0x128,b+8});
    }
    ~World() { Call(0x4fb400,{},{u+8}); }
    void Run() {
        task=Call(0x6cf220,{0,0,0,0,0,P(&parent)},{P(command)+0x124});
        Check(task && Word(P(command)+0x34)==task+0x34 && Word(thread+0x10)==task);
        for (U tick=0;;++tick) {
            Check(tick<32);
            int result=int(Call(0x6cf2a0,{0,task}));
            if (Spawn::calls) {
                auto& d=Spawn::last;
                Check(d.army==dest && d.bp==P(bp[0]) && !d.builder && !d.data[0]);
                Show(d.flag24);Show(d.flag25);Show(d.mode);Show(d.flag30);
                Show(Bits(d.pose[4]));Show(Bits(d.pose[5]));Show(Bits(d.pose[6]));
            }
            Show(U(result));Show(Word(task+0x4c));Show(Word(task+0x50));
            if (result<0) break;
            Check(!Spawn::calls);
        }
        Call(0x6ceff0,{0,task},{1});task=0;
        Check(Word(P(command)+0x34)==P(command)+0x34);
        Call(0x664000,{P(command)+0x128,0});
        Show(Word(dest+0x308));Show(Byte(dest+0x30c));
        Show(Byte(b+0x1a9));Show(Word(proxy+0x1c));
        Show(Word(b+0x98c));Show(Word(t+0x94));Show(Word(t+0x310));
    }
};
} // namespace completion

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    transferlua::Register();Call(0x1097ec0);
    int rc=completion::Cases<completion::World>(argc,argv);
    weaponvm::Finish();
    return rc;
}
