#include "unit_runtime.h"
#include "unit_weapon.h"
#include "command_list.h"
#include "../cmdgroups_fixture.h"

namespace cmdgroups {
using bvser32::Word;
static B& Byte(U p) { return *reinterpret_cast<B*>(p); }
struct Grid {
    std::uint16_t w=width,h=height;
    U spare=0;
    Cell origin{-2,1};
    const B* data=nullptr;
};
struct Group {
    U data[0xa0/4]{};
    U control[3]{P(data),0,1};
    Group() {
        Byte(P(data)+8)=42;Byte(P(data)+10)=15;
        data[0x88/4]=4*64;
    }
    U Weak() const { return P(control); }
};
struct Agent {
    U data[0x88/4]{},desc[0x38/4]{};
    U& Link() { return data[0x44/4]; }
};
struct Attacker {
    U data[0x98/4]{};
    weaponunit32::Weapon weapons[2];
    U pointers[2]{weapons[0].Obj(),weapons[1].Obj()};
    Attacker() {
        data[0]=0x1367f84;
        data[0x90/4]=P(pointers);
        data[0x94/4]=P(pointers+2);
    }
};
struct Queue {
    U data[11]{},slots[4]{};
    void Init(U c,U size) {
        data[4]=P(slots);data[5]=data[6]=P(slots+2*size);
        slots[0]=slots[2]=c+4;
    }
};
static U available;
static Group* pool;
static Agent* agents;
extern "C" __attribute__((used)) U __cdecl NewGroup(U* out) {
    Check(available<slots);
    auto& g=pool[available++];
    ++g.control[2];
    g.data[0x88/4]=64;
    *out=g.Weak();
    return P(out);
}
static __attribute__((naked)) void Create() {
    asm volatile("pushl %esi\n\tcall _NewGroup\n\taddl $4,%esp\n\tret");
}
extern "C" __attribute__((used)) void __cdecl JoinGroup(Agent* a,U* weak) {
    auto p=Word(*weak);
    Check(p && Word(*weak+8)==2);
    Show(10+U(a-agents));Show(Byte(p+8));
    Word(p+0x88)+=64;
    a->Link()=*weak;
}
static __attribute__((naked)) void Join() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _JoinGroup\n\taddl $8,%esp\n\tret $4");
}
static void __stdcall LeaveGroup(Agent* a) {
    if (a->Link() && Word(a->Link())) {
        Show(20+U(a-agents));a->Link()=0;
    }
}
static void* __cdecl Resize(void* p,std::size_t n) { return std::realloc(p,n); }
struct Original {
    unit32::Unit units[count];
    Agent nav[count];
    Attacker attack[count];
    Queue queue[count];
    Group groups[slots];
    cmdlist32::Command cmd;
    U members[count]{};
    U sim[0x940/4]{},map[0x1540/4]{};
    std::uint16_t samples[(width+1)*(height+1)]{};
    U heights[3]{P(samples),width+1,height+1};
    Grid layers[3];
    U pointers[3]{},holders[3]{},catalog[5]{},owner=P(catalog);
    static void Init() {
        bvser32::Redirect();
        HookJump(0xbbb800,reinterpret_cast<void*>(Resize));
        HookJump(0xb429d0,reinterpret_cast<void*>(Create));
        HookJump(0xb379e0,reinterpret_cast<void*>(LeaveGroup));
        HookJump(0xb37ac0,reinterpret_cast<void*>(Join));
    }
    explicit Original(const Data& d) {
        available=3;pool=groups;agents=nav;
        Word(0x18ca52c)=P(sim);Byte(0x18ca50d)=d.checks;
        sim[0x8d0/4]=P(map);sim[0x92c/4]=P(&owner);sim[0x930/4]=P(pool);
        map[0]=P(heights);map[0x1534/4]=1;
        map[0x1538/4]=d.water?0x3f800000u:0xbf800000u;
        catalog[1]=P(holders);catalog[2]=P(holders+3);
        for (U i=0;i<3;++i) {
            layers[i].data=d.zones[i];
            pointers[i]=P(layers+i);holders[i]=P(pointers+i);
        }
        auto c=cmd.Addr();
        Word(c+0x100)=P(members);Word(c+0x104)=P(members+d.n);
        Word(c+0x98)=d.type;Word(c+0x124)=2;
        float p[]{float(d.target.x),0,float(d.target.z)};
        std::memcpy(reinterpret_cast<void*>(c+0x130),p,sizeof p);
        Byte(c+0x120)=d.formed;Byte(c+0x121)=d.queued;
        for (U i=0;i<d.n;++i) {
            auto& m=d.members[i];
            auto& a=nav[i];
            auto u=units[i].Obj();
            Word(u+0x1ac)=P(sim);Byte(u+0x9af)=m.flag;Word(u+0x154)=m.layer;
            Word(u+0x768)=m.agent?P(&a):0;
            a.data[2]=P(a.desc);Byte(P(a.desc)+0x35)=B(m.tag);
            std::memcpy(reinterpret_cast<void*>(P(&a)+0x19),&m.cell,4);
            if (m.group) a.Link()=groups[m.group].Weak();
            if (m.queue) {
                Word(u+0x75c)=P(&queue[i]);queue[i].Init(c,m.queue);
            }
            auto& w=attack[i].weapons;
            Word(w[0].Obj()+0x7c)=~0u;
            Byte(w[1].Obj()+0x10c)=m.enabled;Word(w[1].Obj()+0x7c)=m.mask;
            Word(u+0x848)=m.attack?P(&attack[i]):0;
            members[i]=u+8;
        }
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Probe(const Data& d) {
        U v[2]{},n=0;
        Check(Call(0x7f5ea0,{0,P(v)})==P(v));
        for (U size:{d.n,d.n+1,d.n+2,2u,6u,15u,0u}) {
            if (size>n && (size&1)) Call(0x7f6bc0,{P(v),0,size-n});
            else Call(0x7f5ee0,{P(v),0,size});
            Check(v[1]-v[0]==size*4);
            for (U j=0;j<size;++j) {
                U& slot=Word(v[0]+4*j);
                if (j<n) Check(slot==units[j%count].Obj());
                else slot=units[j%count].Obj();
            }
            Show(v[0] ? (Word(v[0]-4)-v[0])/4 : 0);
            n=size;
        }
        Call(0x7f5eb0,{0,P(v)});
        for (U i=0;i<d.n;++i) {
            U p=Pack(d.members[i].cell),q=Pack(d.target),r=0;
            U grid=P(&layers[1+(i&1)]);
            Check(Call(0xb54a70,{P(&r),0,grid},{p})==P(&r));
            Show(r);
            Show(Call(0xb583f0,{0,0,0,0,grid,P(&q)},{P(&p)})&255);
            Show(p);Show(q);
            Show(Call(0x693d30,{0,P(&attack[i])},{1u<<(i%3)})&255);
        }
    }
    void Plan() { Call(0x7f3b30,{0,units[0].Obj()},{cmd.Addr()}); }
    void Leave() { Call(0x798ef0,{units[0].Obj()}); }
    void Dump() {
        std::putchar('/');Show(Byte(cmd.Addr()+0x120));Show(Byte(cmd.Addr()+0x121));Show(available);
        for (U i=1;i<available;++i) {
            Show(Byte(P(groups[i].data)+8));Show(Byte(P(groups[i].data)+10));
            Check(groups[i].control[2]==1);
        }
        for (auto& a:nav) {
            U i=0;
            if (a.Link()) for (i=1;i<available && groups[i].Weak()!=a.Link();++i) {}
            Check(i<available); Show(i);
        }
    }
};
} // namespace cmdgroups
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdgroups::Run<cmdgroups::Original>(argc,argv);
}
