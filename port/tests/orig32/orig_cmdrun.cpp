#include "unit_types.h"
#include "command_queue.h"
#include "commandtask.h"
#include "../cmdrun_fixture.h"
#include <set>

namespace cmdrun {
using bvser32::Word;
using cmdqueue32::Queue;
static U owner,roundNo;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Child;
static std::set<Child*> children;
struct Child : command32::Task {
    U index;
    int runs=0;
    static void __thiscall Delete(Child* self,U flags) {
        Check(flags==1 && children.erase(self)==1);
        self->Drop();
        delete self;
    }
    static int __thiscall Execute(Child* self) {
        return ChildStep(roundNo,self->index,self->runs,self->out);
    }
    Child(U parent,U cmd) : command32::Task{},index(cmd) {
        if (parent) Call(0x6d3d50,{0,0,0,0,0,parent},{P(this)});
        else Call(0x6d3ca0,{},{P(this),owner,Word(owner+0x1ac),0});
        static U table[]{P(reinterpret_cast<void*>(Delete)),P(reinterpret_cast<void*>(Execute))};
        vt=P(table);
        children.insert(this);
    }
};
static U __cdecl Make(U parent,U u,U c) {
    Check(u==owner);
    U index=Word(c+0x40)-0x1100;
    Show((parent?0x20:0x40)+index);
    if (!parent && Skip(roundNo,index)) return 0;
    return P(new Child(parent,index));
}
extern "C" __attribute__((used)) void __cdecl CmdIdle(U u) { Check(u==owner);Show(0x99); }
extern "C" __attribute__((used)) void __cdecl CmdAdded(U u) { Check(u==owner);Show(0x98); }
static __attribute__((naked)) void Idle() {
    asm volatile("pushl %eax\n\tcall _CmdIdle\n\taddl $4,%esp\n\tret");
}
static __attribute__((naked)) void Added() {
    asm volatile("pushl %esi\n\tcall _CmdAdded\n\taddl $4,%esp\n\tret");
}

struct Rules {
    U* vt;
    U table[51]{},category[10]{};
    static U __thiscall Lookup(Rules* self,const char* name) {
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        return P(self->category);
    }
    Rules() : vt(table) { table[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Original {
    unit32::Unit unit;
    U u=unit.Obj();
    Rules rules;
    U target[0x900/4]{0x135aef0};
    cmdlist32::Command cmds[count];
    cmdlist32::Immediate immediate{u};
    Queue q{u},other{u};
    alignas(8) U simData[0xb70/4]{},normal[18]{},il[18]{};
    U sim=P(simData),a=P(normal),b=P(il);
    static void Init() {
        taskcounts32::Prepare();
        bvser32::Redirect();
        CheckClean(); // cache task type names before the blueprint type_name stub
        unit32::Register();
        Call(0x1069950); Call(0x1069ef0); Call(0xb661b0);
        HookJump(0x6d3f30,reinterpret_cast<void*>(Make));
        HookJump(0x79a620,reinterpret_cast<void*>(Idle));
        HookJump(0x7a0c90,reinterpret_cast<void*>(Added));
        for (U address:{0x651c40,0x651c50,0x651c70,0x651c80}) {
            U word=0;
            Call(address,{0,P(&word)},{0});
            Check(word==(address<0x651c70 ? 0x13649bc:0x13649c8));
        }
        U blank[18]{};
        Check(Call(0x6523d0,{0,0,0,0,P(blank)})==P(blank));
        Check(blank[16]==0x100 && !blank[17]);
        Call(0x652420,{0,P(blank)},{0});
        Check(Call(0x652cd0,{},{P(blank)})==P(blank));
        Check(!blank[13] && !blank[14] && blank[16] && !blank[17]);
        Call(0x652c70,{0,P(blank)},{0});
        U tree[3]{};
        tree[1]=Call(0x655460);
        Word(tree[1])=Word(tree[1]+4)=Word(tree[1]+8)=tree[1];
        Byte(tree[1]+0x15)=1;
        Call(0x652ca0,{P(tree)});
        Check(!tree[1] && !tree[2]);
        CheckClean();
    }
    explicit Original(U n) {
        roundNo=n; owner=u;
        Word(u+0x198)=n+0x2200;
        Word(u+0x1ac)=sim;
        Word(u+0x75c)=P(n%2?&other:&q);
        Word(u+0x760)=P(n%2?&q:&other);
        Word(u+0x764)=P(&immediate);
        Word(sim+0x8cc)=P(&rules);
        Call(0xb7f3f0,{sim+0x58});
        Call(0x408d00,{sim+0x980});
        Check(Call(0x651f20,{},{a,u,n%2?P(&q):0})==a);
        Check(Call(0x6528c0,{0,u},{b})==b);
        Word(u+0x84c+(n%2)*4)=a+0x30;
        Word(u+0x854)=b+0x30;
        Check(Word(a+0x44)==P(&q) && Word(b+0x34)==P(&immediate));
        Check(q.head.next==reinterpret_cast<cmdqueue32::Ring*>(a+0x38));
        for (U i=0;i<count;++i) {
            U c=P(cmds+i);
            Word(c+0x3c)=sim;
            Word(c+0x40)=0x1100+i;
            Word(c+0x5c)=P(target);
            Word(c+0x98)=Type(n,i);
            Word(c+0xe0)=3;
            Word(c+0xe4)=i ? 1:1+(n/36)%3;
            Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
            Word(c+0x100)=Word(c+0x104)=Word(c+0x10c)=c+0x110;
            Word(c+0x108)=c+0x120;
            Word(c+0x124)=U(Target(n));
        }
        Byte(u+0x365)=1;
    }
    ~Original() {
        Call(0x657420,{0,a+0x30},{0});
        Call(0x657410,{0,b+0x30},{0});
        Check(q.head.next==&q.head);
        Call(0x408d40,{},{sim+0x980});
        // The original leaves unowned roots alive after discarding the map.
        while (!children.empty()) {
            auto* child=*children.begin();
            Check(!child->thread);
            Child::Delete(child,1);
        }
    }
    void Block(U state) {
        Byte(u+0x18c)=state==1;
        Byte(u+0x18d)=state==2;
        Word(u+0x318)=state==3?1u<<14:0;
        Word(u+0x31c)=state==4?1u<<9:0;
        Byte(u+0x363)=state==5;
    }
    void Repeat() { Byte(a+0x40)=1;Word(a+0x2c)=1;Byte(u+0x368)=1; }
    void Add(U i) { Call(0x7fa930,{P(&q)},{P(cmds+i)}); }
    void AddImmediate(U i) {
        U c=P(cmds+i);
        Call(0x7f4470,{0,0,0,0,u,c});
        immediate.Push(c);
        if (i==6) immediate.Push(0);
        Byte(c+0x149)=0;
    }
    void Cancel() { Call(0x7fb210,{P(&q)}); }
    void Clear() { Call(0x7fafc0,{},{P(&q)}); }
    void Detach() { Call(0x652e50,{0,b+0x30}); }
    void Wake() {
        Call(0x652330,{0,a+0x30});
        Call(0x652c30,{0,b+0x30});
    }
    void Tick() { Call(0x408ec0,{0,sim+0x980});Trace(); }
    void Trace() {
        U x=normal[3],y=il[3];
        State(Byte(a+0x40),Byte(a+0x41),normal[11],Byte(x+0x18),Word(x+0x14),
              Word(x+0x10)!=a,q.lastType,q.values.Size(),Byte(y+0x18),Word(y+0x14),il[17],
              immediate.values.Size());
        for (U i=0;i<q.values.Size();++i) Show(Word(q.values.At(i)+0x40));
        for (auto& cmd:cmds) {
            U c=P(&cmd);
            Entry(Word(c+0x100)!=Word(c+0x104),Byte(c+0x149),int(Word(c+0xe4)));
        }
    }
    static void CheckClean() {
        Check(children.empty() && !taskcounts32::Count(0x409980) &&
              !taskcounts32::Count(0x409ab0) && !taskcounts32::Count(0x653f00));
    }
};
} // namespace cmdrun

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdrun::Cases<cmdrun::Original>(argc>1?std::atoi(argv[1]):256);
}
