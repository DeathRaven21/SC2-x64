#include "command_list.h"
#include "unit_runtime.h"
#include <cstddef>
#include "../cmdunits_fixture.h"

namespace cmdunits {
using namespace bvser32;
struct Agent {
    U pad[2]{},data=0,rest[14]{},group=0;
    unsigned char desc[0x38]{};
    U owner[3]{};
};
static_assert(offsetof(Agent,group)==0x44);
struct OriginalUnit : unit32::Unit {
    Agent agent;
    U Addr() const { return P(this); }
};
struct OriginalCommand : cmdlist32::Command {
    OriginalCommand() {
        Word(Addr()+0xf8)=Word(Addr()+0xfc)=Addr()+0xf8;
        Word(Addr()+0x100)=Word(Addr()+0x104)=Word(Addr()+0x10c)=Addr()+0x110;
        Word(Addr()+0x108)=Addr()+0x120;
    }
    ~OriginalCommand() {
        auto start=Word(Addr()+0x100);
        if (start!=Addr()+0x110) Call(0xefe003,{},{start});
    }
};

// The path manager would consume this weak copy in NavigationAgent::JoinGroup.
// Validate the temporary reference while the original still owns it.
static void __stdcall Join(U weak) {
    auto control=Word(weak);
    Check(Word(control+8)==2 && Word(control));
    std::putchar('g');
    Show(Word(control));
}

struct State32 {
    OriginalUnit actors[nUnits];
    OriginalCommand commands[nCommands];
    cmdlist32::Immediate queues[nUnits];
    static void Prepare() {
        U weak=~0u;
        Call(0x7f5820,{P(&weak)});
        Check(!weak);
        HookJump(0xb37ac0,reinterpret_cast<void*>(&Join));
    }
    void Configure(U i,U id,U tag,U mode) {
        auto& actor=actors[i];
        auto& agent=actor.agent;
        Word(actor.Addr()+0x198)=id;
        Word(actor.Addr()+0x768)=mode ? P(&agent) : 0;
        agent.data=P(agent.desc);
        agent.desc[0x35]=tag;
        agent.group=(mode>1)?P(agent.owner):0;
        agent.owner[0]=mode>2?i+1:0;
        agent.owner[2]=1;
    }
    void Related(U i,U j) {
        auto p=actors[i].Addr();
        U other=j==nUnits?0:actors[j].Addr();
        Word(p+0x774)=other?other+4:0;
        Check(Call(0x6575a0,{p})==other);
    }
    void Change(U c,U i,bool add,bool front,U dead,U n,bool group) {
        U command=commands[c].Addr();
        U unit=i==nUnits?0:actors[i].Addr();
        *reinterpret_cast<unsigned char*>(command+0x120)=group;
        auto& dirty=*reinterpret_cast<unsigned char*>(command+0x149);
        dirty=0;
        if (unit) {
            *reinterpret_cast<unsigned char*>(unit+0x18d)=dead&1;
            *reinterpret_cast<unsigned char*>(unit+0x1a9)=(dead>>1)&1;
        }
        if (c==direct) {
            if (add) Call(0x7f4470,{0,0,0,0,unit,command});
            else Call(0x7f44b0,{unit,0,0,0,command});
        } else {
            auto& v=queues[unit?i:0].values;
            U index=n%(v.Size()+1);
            if (!front) index=~index;
            if (add) Call(0x7f4270,{0,index,command},{unit,P(&v)});
            else Call(0x7f4420,{unit,P(&v),0,0,command});
        }
        std::putchar('0'+dirty);
    }
    void Dump() {
        for (auto& cmd:commands) {
            std::putchar('/');
            U first=Word(cmd.Addr()+0x100),end=Word(cmd.Addr()+0x104);
            Show((Word(cmd.Addr()+0x108)-first)/4);
            for (U j=first;j!=end;j+=4) Show(Word(Word(j)+0x190));
            std::putchar(':');
            for (U p=cmd.head;p;p=Word(p+4)) {
                bool found=false;
                for (U i=0;i<nUnits;++i) {
                    auto& v=queues[i].values;
                    if (p>=v.begin && p<v.end) {
                        Show(i*16+(p-v.begin)/8);
                        found=true;
                        break;
                    }
                }
                Check(found);
            }
        }
        for (U i=0;i<nUnits;++i) {
            std::putchar('|');
            auto& v=queues[i].values;
            Show((v.cap-v.begin)/8);
            for (U j=0;j<v.Size();++j) Show((v.At(j)-P(commands))/sizeof(OriginalCommand));
            Check(actors[i].agent.owner[2]==1);
        }
    }
};
} // namespace cmdunits

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdunits::Run<cmdunits::State32>(argc>1?std::atoi(argv[1]):256);
}
