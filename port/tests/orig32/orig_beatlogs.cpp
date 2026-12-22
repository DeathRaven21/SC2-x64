#include "bvser.h"
#include "statvalues.h"
#include "../beatlogs_fixture.h"

namespace beatlogs {
using bvser32::Word;
static int __stdcall Delete(const char* name) { Remove(name);return 1; }
static U __thiscall Limit(U setting) { return setting+4; }
// The close block owns log state only. Stop before detaching the Lua VM.
static void __attribute__((naked)) Finish() {
    asm volatile("pushl %ebp\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n\t"
                 "subl $0x50,%esp\n\tmovl %eax,%ebp\n\txorl %ebx,%ebx\n\t"
                 "movl $0x8784ba,%eax\n\tcall *%eax\n\taddl $0x50,%esp\n\t"
                 "popl %edi\n\tpopl %esi\n\tpopl %ebx\n\tpopl %ebp\n\tret");
}
static void __attribute__((naked)) End() { asm volatile("ret"); }
static stats32::Text& Text(U p) { return *reinterpret_cast<stats32::Text*>(p); }
struct Original {
    U body[0xb70/4]{},sim=P(body),methods[3]{},setting[2]{},slots[1]{P(setting)};
    explicit Original(Trial trial) {
        methods[2]=P(reinterpret_cast<void*>(Limit));
        setting[0]=P(methods);
        Word(0x18e4dd0)=0;
        *reinterpret_cast<unsigned char*>(0x18ca50f)=trial.Keep();
        Word(sim+0x9fc)=P(slots);
        Word(sim+0xa00)=P(slots+1);
        Word(sim+0x50)=1;
        Word(sim+0x918)=trial.Start();
        stats32::Init(Text(sim+8),trial.Directory());
        stats32::Init(Text(sim+0x28),"");
        Call(0x4ea3c0,{0,0,0,0,sim+0x44});
        stats32::Text path{};
        Check(Call(0x873930,{sim+8,trial.Start()},{P(&path)})==P(&path));
        Word(sim+0x24)=P(Open(stats32::Take(path).c_str(),"w"));
    }
    void Rotate(U beat,int limit,bool desync) {
        setting[1]=U(limit);
        Word(sim+0x918)=beat;
        if (desync) {
            Word(sim+0x50)=0;
            Call(0x4ea3e0,{0,0,0,0,sim+0x44});
            Call(0x4ea3c0,{0,0,0,0,sim+0x44});
        }
        Call(0x87e6a0,{0,0,0,0,sim});
        std::printf(" %u%u/%u",unsigned(Word(sim+0x24)!=0),Word(sim+0x50)&255,Word(sim+0x4c));
        U head=Word(sim+0x48);
        for (U it=Word(head);it!=head;it=Word(it)) std::printf(" [%s]",Text(it+8).c_str());
    }
    ~Original() {
        Call(P(reinterpret_cast<void*>(Finish)),{sim});
        Check(!Word(sim+0x4c));
        Call(0x4ea3e0,{0,0,0,0,sim+0x44});
        Call(0x4034a0,{0,sim+0x28});
        Call(0x4034a0,{0,sim+8});
    }
};
} // namespace beatlogs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xf00d0b,reinterpret_cast<void*>(beatlogs::Close));
    HookJump(0xf0124c,reinterpret_cast<void*>(beatlogs::Open));
    SetImport(0x10c54a8,reinterpret_cast<void*>(beatlogs::Delete));
    HookJump(0x87859b,reinterpret_cast<void*>(beatlogs::End));
    return beatlogs::Cases<beatlogs::Original>(argc,argv);
}
