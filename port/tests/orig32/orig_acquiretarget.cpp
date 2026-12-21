#include "weapon_script.h"
#include "command_queue.h"
#include "height_map.h"
#include "spatial_entities.h"
#include "../acquiretarget_fixture.h"
#include <cstdarg>

namespace acquire {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl Format(char* out,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(out,count,fmt,args);
}
static U __thiscall GetRecon(U* self) { return self[1]; }
static U __thiscall Find(U* self,U unit) { Check(self[2]==unit);return self[1]; }
struct Rules {
    U slots[51]{},vt=P(slots),empty[10]{};
    static U __thiscall Lookup(void* self,const char* name) {
        Check(!std::strcmp(name,"BENIGN") || !std::strcmp(name,"MOBILE"));
        return P(self)+4;
    }
    Rules() { slots[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Dispatch {
    U* vt;
    static void __thiscall Wake(Dispatch*) { Print(U(0xd00)); }
    Dispatch() { static U slots[]{0,P(reinterpret_cast<void*>(Wake))};vt=slots; }
};
struct DB {
    struct Node {
        Node *left,*parent,*right;
        U key,value;
        unsigned char color=1,nil=0;
    };
    U proxy=0;
    Node* head;
    U size=1;
    Node item{},end{};
    explicit DB(U weak) : head(&end) {
        end.nil=1;end.left=end.parent=end.right=&item;
        item.left=item.parent=item.right=head;item.key=5;item.value=weak;
    }
};
struct Original : weaponvm::Script {
    Rules rules;
    terrain32::Map heights{16,16};
    spatial32::Space space{16,16};
    U map[0x1578/4]{P(&heights),0,0,0,16,16},sim[0xb70/4]{};
    unit32::Unit owner,victim,parent;
    unit32::Entity plain;
    U u=owner.Obj(),v=victim.Entity(),p=plain.Obj(),body[0x900/4]{},bp[0x3c0/4]{},b=P(bp);
    U blip[0x790/4]{0x136715c},record[13]{0,4};
    DB indexed{v};
    Dispatch dispatch;
    cmdqueue32::Queue orders{u};
    U commands[0xcd0/4]{};
    U armyMethods[48]{},reconMethods[20]{},enemy[3]{0,0,1};
    U recon[3]{P(reconMethods),0,victim.Obj()},army[0x210/4]{P(armyMethods),P(recon)};
    weaponunit32::Weapon competitor;
    U attack[0xb0/4]{0x1367f84},a=P(attack),slots[2]{competitor.Obj(),w},pa[0xb0/4]{0x1367f84};
    U entries[2]{v+4,0},priority[10]{},queue[12]{},cmd[0x170/4]{},cmds[2]{P(cmd)+4};
    scripttask32::Stage stage;
    U task[10]{},t=P(task),thread=0,probe[13]{};
    Original() : Script(setup) {
        HookJump(0xf21edc,reinterpret_cast<void*>(Format));
        for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x106fdf0}) Call(f);
        Word(0x18cebbc)=0x7fc00000;
        std::fill_n(heights.Data(),17*17,384);
        Word(P(sim)+0x8cc)=P(&rules.vt);Word(P(sim)+0x8d0)=P(map);Word(P(sim)+0x928)=P(&space);
        Call(0xb7f3f0,{P(sim)+0x58});
        Word(P(sim)+0x9cc)=P(&indexed);Word(P(sim)+0x9d0)=P(commands);
        Word(P(sim)+0x8dc)=P(state.wrapper);
        Word(P(sim)+0xae8)=Word(P(sim)+0xaec)=P(sim)+0xae8;
        Word(0x18ca52c)=P(sim);
        Check(Call(0x7eb8f0,{},{P(commands),P(sim)})==P(commands));
        Word(u+0x84c)=P(&dispatch);Word(u+0x738)=~0u;
        armyMethods[47]=0x80b870;
        Word(u+0x198)=3;Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);Word(u+0x848)=a;
        Word(u+0x1b0)=P(army);Word(u+0xa0)=Word(u+0xd8)=Bits(1);
        Word(u+0xb0)=Word(u+0xb8)=Word(u+0xd4)=Bits(2);
        Word(u+0x75c)=P(queue);queue[4]=P(cmds);queue[5]=P(cmds)+8;
        Word(u+0x8c8)=P(entries);
        Word(parent.Obj()+0x848)=P(pa);
        armyMethods[8]=P(reinterpret_cast<void*>(GetRecon));
        reconMethods[19]=P(reinterpret_cast<void*>(Find));
        Word(P(army)+0x128)=P(army)+0x138;Word(P(army)+0x12c)=P(army)+0x13c;Word(P(army)+0x138)=2;
        Word(P(blip)+0x75c)=P(record);Word(P(blip)+0x2cc)=v+4;
        Word(a+0x40)=u;Word(a+0x90)=P(slots);Word(a+0x94)=P(slots+2);
        for (U e:{v,p}) {
            Word(e+0x190)=e==v?5:7;Word(e+0x194)=P(body);
            Word(e+0x1a4)=P(sim);Word(e+0x14c)=1;Word(e+0x1a8)=P(enemy);
            Word(e+0x98)=Word(e+0xd0)=Word(e+0x1ac)=Bits(1);
            Word(e+0xa8)=Bits(e==v?3:4);Word(e+0xb0)=Bits(2);
        }
        Word(b+0x84)=6;Word(b+0xc8)=Bits(180);Word(b+0x11c)=Bits(1.5f);
        Call(0x5aa410,{0,0,0,0,b+0x288});
        for (U item:slots) {
            Word(item+0x44)=P(sim);Word(item+0x48)=b;Word(item+0x50)=a;
            Word(item+0x54)=u;Word(item+0x7c)=127;Word(item+0x98)=~0u;
            Word(item+0xc4)=Bits(4);Word(item+0xcc)=Bits(16);Word(item+0xd0)=Bits(50);
        }
        Word(w+0x164)=P(priority);Word(w+0x168)=P(priority+10);
        priority[4]=P(priority+8);priority[5]=P(priority+9);priority[8]=1;
        Call(0x7e5fc0,{w+0x170});Word(w+0x58)=t;
        Check(Call(0x7dcc90,{0,0,0,0,0,w},{t})==t);
        thread=Call(0x408e30,{0,0,0,0,t,P(stage.data)},{0});
        probe[10]=w;probe[11]=a;probe[12]=u;
    }
    ~Original() {
        Call(0x7eb9a0,{},{P(commands)});
        stage.Destroy();
        Call(0x7dcc40,{},{t});
        Call(0x7e5fd0,{0,0,0,0,w+0x170});
        for (U ptr:{slots[0]+0x60,w+0x60,a+0x6c,P(pa)+0x6c,u+0x794}) Call(0x664000,{ptr,0});
        Call(0x5a7c20,{b+0x288});
        Check(!Word(v+4) && !Word(p+4));
    }
    void Target(U dst,U kind) {
        Word(dst)=kind==3?2:kind?1:0;
        Call(0x664000,{dst+4,kind==1?v:kind==2?p:0});
        Word(dst+12)=Bits(kind==3?7:3);Word(dst+16)=Bits(3);Word(dst+20)=Bits(2);
        Word(dst+24)=~0u;Word(dst+28)=0;
    }
    void Run(const Case& s) {
        Word(a+0x44)=s.primary?slots[s.primary-1]:0;Word(a+0x88)=s.acquired;
        Word(u+0x318)=s.state;Word(u+0x740)=s.hold;Byte(P(body)+0x229)=s.unpack;
        Word(u+0xcc)=Bits(s.moving?0:2);Word(u+0x8cc)=P(entries)+(s.candidate?8:0);
        Word(u+0x1f4)=s.parent?parent.Entity()+4:0;
        Byte(w+0x10c)=s.enabled;Byte(slots[0]+0x10c)=0;Byte(u+0x9b2)=0;
        Byte(b+0x130)=s.manual;Byte(b+0x13d)=s.stop;Byte(b+0x137)=s.prefer;
        Byte(b+0x123)=s.automatic;Byte(b+0x122)=s.recheck;Byte(b+0x13a)=s.unique;
        Byte(b+0x136)=s.ignorePrimary;Byte(b+0x13e)=s.directional;
        Word(b+0x118)=Bits(s.interval);Word(b+0x88)=s.projectile;
        Word(v+0xa8)=Bits(s.distant?13:3);recon[1]=s.hidden?0:P(blip);
        Call(0x408250,{t,0},{0});Word(thread+0x14)=3;Call(0x4087f0,{thread});
        Call(0x7e1110,{w});Call(0x7e0f10,{0,0,0,0,p,w});
        Word(w+0x9c)=97;Word(w+0xa0)=31;
        Target(w+0x5c,s.current);Target(a+0x68,s.desired);Target(slots[0]+0x5c,s.other);
        Target(P(pa)+0x68,2);
        Word(u+0x75c)=s.orders?P(&orders):P(queue);
        Print(Call(0x6968d0,{0,P(probe)}));
        if (s.orders) {
            Check(orders.values.Size()==1);
            auto c=orders.values.At(0);
            Print(Word(c+0x40));Print(Word(c+0x98));Print(Word(c+0x128)==v+4?1u:0u);
            Call(0x7fafc0,{},{P(&orders)});
            Call(0x7f3070,{0,c},{1});
        }
        Print(Word(w+0x5c));Print(Word(w+0x74));
        auto e=Word(w+0x60);
        Print(e?Word(e-4+0x190):0u);
        Print(Word(w+0x68));Print(U(Byte(w+0x78)));
        Print(U(Byte(u+0x9b2))+2*U(Word(u+0x794)==P(blip)+4)+4*U(Byte(thread+0x18)));
        Print(Word(thread+0x14));Print(Word(w+0x9c));Print(Word(w+0xa0));
        Print(Word(w+0x174)==Word(w+0x178)?0u:Word(Word(w+0x174)+8));
    }
    void Digest() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(words)});
        for (U word:words) Print(word);
    }
};
} // namespace acquire
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();spatial32::Prepare();
    for (unsigned fn:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,
               0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(fn);
    int rc=acquire::Cases<acquire::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
