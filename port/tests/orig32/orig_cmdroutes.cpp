#include "unit_types.h"
#include "command_queue.h"
#include "script_task.h"
#include "commandtask.h"
#include "spatial_entities.h"
#include "../cmdroutes_fixture.h"

namespace cmdroutes {
using bvser32::Word;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
inline void String(U p,const char* s) {
    U n=std::strlen(s);
    Check(n<16);std::memcpy(reinterpret_cast<void*>(p+4),s,n+1);
    Word(p+20)=n;Word(p+24)=15;
}
static U owner,command,base,next,sim;
static void Words(U p,U n) { for (U i=0;i<n;++i) Show(Word(p+4*i)); }
static void Unit(U u) { Show(u?Word(u+0x198):0); }
static void Target(U p) {
    Show(Word(p));U weak=Word(p+4);Show(weak?Word(weak-4+0x190):0);Words(p+12,3);
}
static void Members(U p) {
    U first=Word(p+8),end=Word(p+12);
    Show((end-first)/4);
    for (U it=first;it!=end;it+=4) Show(Word(Word(it)+0x190));
}

// The unported leaf factories have several x86 register conventions.
// Record their arguments before any caller-owned temporary goes out of scope.
extern "C" __attribute__((used)) U __cdecl Route(U code,U edi,U esi,const U* args) {
    Show(code);
    U p=args[0];
    switch (code) {
    case 0x6e6870: Check(args[1]==command);Words(P(args+2),3);break;
    case 0x6bb700:case 0x6ee580: Words(args[1],9);break;
    case 0x6c5940: Check(args[1]==next && args[2]==command);Show(args[3]);break;
    case 0x6c2d80: Check(args[1]==next);Words(args[2],3);Words(args[3],4);Words(args[4],3);break;
    case 0x6bc2b0: Target(args[1]);Show(args[2]);break;
    case 0x6bc340:case 0x6e48f0:case 0x6dc4d0:case 0x6f1e50: Target(args[1]);break;
    case 0x6f9ff0: Target(args[1]);Unit(args[2]);Words(args[3]+16,3);Show(args[4]);break;
    case 0x6ee510: Words(args[1],9);Show(args[2]);break;
    case 0x6dead0: Words(args[1],3);break;
    case 0x6cf220:case 0x6f6170: p=edi;Target(args[0]);break;
    case 0x6c35e0: Check(args[1]==next);break;
    case 0x6f7c70: Check(args[1]==command+0x168);break;
    case 0x6c4a00: Unit(args[1]);break;
    case 0x6ef820:case 0x6f0870: break;
    case 0x6df1a0: Words(args[1],9);Unit(args[2]);break;
    case 0x6d1180: p=edi;Members(args[0]);break;
    case 0x6d1b30:case 0x6f56f0:case 0x6cbb10: Unit(esi);break;
    case 0x6ca5e0:case 0x6cafd0: p=edi;Unit(esi);break;
    case 0x6cc710: Unit(edi);break;
    case 0x6fb660: Members(args[1]);break;
    case 0x6d2500: Words(args[1],9);Members(args[2]);break;
    case 0x6fca20: Words(args[1],9);Members(args[2]);Show(args[3]);break;
    case 0x6b2ea0: Unit(args[1]);Check(args[2]==sim && args[3]==command);break;
    case 0x6e0530: Unit(args[1]);Check(args[2]==sim);Words(args[3],3);break;
    default: std::abort();
    }
    Check(p==base || (!p && (code==0x6b2ea0 || code==0x6e0530)));
    return base;
}
#define BIND(code) static __attribute__((naked)) void Stub##code() { \
    asm volatile("leal 4(%esp),%eax\n\tpushl %eax\n\tpushl %esi\n\tpushl %edi\n\tpushl $" #code \
                 "\n\tcall _Route\n\taddl $16,%esp\n\tret"); }
BIND(0x6e6870)
BIND(0x6bb700)
BIND(0x6c5940)
BIND(0x6c2d80)
BIND(0x6bc2b0)
BIND(0x6bc340)
BIND(0x6f9ff0)
BIND(0x6e48f0)
BIND(0x6dc4d0)
BIND(0x6ee510)
BIND(0x6dead0)
BIND(0x6ee580)
BIND(0x6f1e50)
BIND(0x6cf220)
BIND(0x6c35e0)
BIND(0x6f7c70)
BIND(0x6c4a00)
BIND(0x6f6170)
BIND(0x6ef820)
BIND(0x6f0870)
BIND(0x6df1a0)
BIND(0x6d1180)
BIND(0x6d1b30)
BIND(0x6f56f0)
BIND(0x6cbb10)
BIND(0x6ca5e0)
BIND(0x6cafd0)
BIND(0x6cc710)
BIND(0x6fb660)
BIND(0x6d2500)
BIND(0x6fca20)
BIND(0x6b2ea0)
BIND(0x6e0530)
#undef BIND

static void __stdcall Leave(U agent) {
    if (auto link=Word(agent+0x44); link && Word(link)) { Show(0x700);Word(agent+0x44)=0; }
}
// The unarmed fire task clears a null weapon at destruction. As in
// orig_cmdfire, intercept that external call before it touches the target.
static void __cdecl ClearNullWeapon() {}
static void __thiscall Kill(void* self,U source,const char* reason,float amount) {
    Check(P(self)==owner+8 && source==owner+8 && !std::strcmp(reason,"Damage") && !amount);Show(0x710);
}
static void __stdcall Pause(U,const char*) {}
static void __cdecl Log(const char* msg) { BuildAssist(msg); }

struct Rules {
    U *vt,methods[51]{},category[12]{},bits{};
    const Data& d;
    static U __thiscall Lookup(Rules* self,const char* name) {
        self->bits=self->d.mask[Category(name)];return P(self->category);
    }
    explicit Rules(const Data& data):vt(methods),d(data) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=0;category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Api {
    U* vt;
    U methods[46]{};
    const Data& d;
    static bool __thiscall UseGoal(Api* self) { Show(0x742);return self->d.byGoal; }
    static bool __thiscall Teleporter(Api* self) { Show(0x740);return self->d.teleporter; }
    static bool __thiscall Terminus(Api* self) { Show(0x741);return self->d.terminus; }
    static U __thiscall Cargo(Api* self,U dest,bool all) {
        Check(!all);Show(0x744);
        Word(dest)=Word(dest+4)=dest;
        Word(dest+8)=Word(dest+20)=dest+24;
        Word(dest+12)=dest+24+4*U(self->d.cargo);Word(dest+16)=dest+40;
        Word(dest+24)=owner+8;
        return dest;
    }
    static int __thiscall Ammo(Api* self,int slot) { Show(0x720+slot);return self->d.Ammo(); }
    static void __thiscall Build(Api*,int slot) { Show(0x730+slot); }
    static void __thiscall Abort(Api*,bool force) { Show(0x80+force); }
    static void __thiscall Detach(Api*,U child) { Check(child==owner);Show(0x743); }
    struct Vector { float x,y,z; };
    static bool __thiscall Teleport(Api*,Vector p) { Show(0x745);Point(p.x,p.y,p.z);return true; }
    explicit Api(const Data& data,bool silo):vt(methods),d(data) {
        methods[1]=P(reinterpret_cast<void*>(UseGoal));methods[2]=P(reinterpret_cast<void*>(Teleporter));
        methods[3]=P(reinterpret_cast<void*>(Terminus));methods[4]=P(reinterpret_cast<void*>(Cargo));
        methods[5]=P(reinterpret_cast<void*>(Ammo));
        methods[8]=silo?P(reinterpret_cast<void*>(Build)):P(reinterpret_cast<void*>(Abort));
        methods[14]=P(reinterpret_cast<void*>(Detach));methods[45]=P(reinterpret_cast<void*>(Teleport));
    }
};

struct Original {
    const Data& d;
    Rules rules;
    Api api,silo;
    script32::State vm;
    unit32::Unit actors[3];
    cmdlist32::Command cmd;
    command32::Task parent{};
    U raw[0xb70/4]{},bp[3][0x900/4]{},army[0x240/4]{},blip[0x300/4]{0x136715c};
    U motion[0x94/4]{},agent[0x90/4]{},group[40]{},control[3]{P(group),0,1};
    U queue[11]{},slots[2]{},stage[5]{},thread[7]{},info[14]{},ability[0x300/4]{};
    U proxy=0,blocks[10]{},pages[10][4]{};

    static void Init() {
        taskcounts32::Prepare();bvser32::Redirect();spatial32::Prepare();
        for (U f:{0xb5ec70,0x409980,0x409ab0,0x653f00,0x65b6d0,0x4fbff0,0x7f6240}) Call(f);
        unit32::Register();Call(0x1069950);Call(0x1069ef0);
        for (U f:{0x1066240,0x10662a0,0x10662b0,0x107a100,0xb661b0}) Call(f);
        HookJump(0xb379e0,reinterpret_cast<void*>(Leave));
        HookJump(0x7df390,reinterpret_cast<void*>(ClearNullWeapon));
        HookJump(0x79aa90,reinterpret_cast<void*>(Kill));
        HookJump(0x6381f0,reinterpret_cast<void*>(Pause));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
#define BIND(code) HookJump(code,reinterpret_cast<void*>(Stub##code));
        BIND(0x6e6870)
        BIND(0x6bb700)
        BIND(0x6c5940)
        BIND(0x6c2d80)
        BIND(0x6bc2b0)
        BIND(0x6bc340)
        BIND(0x6f9ff0)
        BIND(0x6e48f0)
        BIND(0x6dc4d0)
        BIND(0x6ee510)
        BIND(0x6dead0)
        BIND(0x6ee580)
        BIND(0x6f1e50)
        BIND(0x6cf220)
        BIND(0x6c35e0)
        BIND(0x6f7c70)
        BIND(0x6c4a00)
        BIND(0x6f6170)
        BIND(0x6ef820)
        BIND(0x6f0870)
        BIND(0x6df1a0)
        BIND(0x6d1180)
        BIND(0x6d1b30)
        BIND(0x6f56f0)
        BIND(0x6cbb10)
        BIND(0x6ca5e0)
        BIND(0x6cafd0)
        BIND(0x6cc710)
        BIND(0x6fb660)
        BIND(0x6d2500)
        BIND(0x6fca20)
        BIND(0x6b2ea0)
        BIND(0x6e0530)
#undef BIND
    }
    explicit Original(const Data& input):d(input),rules(d),api(d,false),silo(d,true) {
        auto u=owner=actors[0].Obj(),c=command=cmd.Addr();base=P(&parent);sim=P(raw);
        Word(sim+0x8cc)=P(&rules);Word(0x18ca52c)=sim;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        proxy=sim+0xac8;Word(proxy)=P(&proxy);Word(proxy+16)=P(blocks);Word(proxy+20)=10;
        for (U k=0;k<10;++k) blocks[k]=P(pages[k]);
        Word(c+0x34)=Word(c+0x38)=c+0x34;
        Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
        Word(c+0x100)=Word(c+0x10c)=c+0x110;Word(c+0x108)=c+0x120;
        Word(c+0x104)=c+0x110+4*d.count;
        for (U i=0;i<3;++i) {
            auto a=actors[i].Obj(),b=P(bp+i);
            Word(b)=0x135aef0;Word(b+0x5c)=i;Word(b+0xdc)=0x203;Word(b+0xb4)=Bits(1);
            Word(a+0x1b4)=Bits(1);
            Word(a+0x1ac)=sim;Word(a+0x1b0)=P(army);Word(a+0x19c)=b;Word(a+0x198)=10+i;
            Word(a+0xb0)=Bits(float(i+4));Word(a+0xb4)=Bits(5);Word(a+0xb8)=Bits(8);
            if (i<d.count) Word(c+0x110+4*i)=a+8;
        }
        if (d.attached) Word(actors[2].Obj()+0x77c)=u+4;
        auto other=actors[1].Obj();
        Byte(other+0x9af)=d.m%2;
        if (d.type==28 && d.m%3) {
            Word(u+0x1f4)=other+12;
            if (d.transport) Word(other+0x864)=P(&api);
        }
        if (d.m%3) Word(other+0x31c)=1<<19;
        if (d.blocked) Word(other+0x318)=1<<17;
        if (d.m==4) Word(u+0x31c)=1<<14;
        Word(u+0x738)=d.caps?~0u:0;
        Word(u+0x860)=d.silo?P(&silo):0;Word(u+0x758)=P(motion);
        Word(u+0x154)=d.Layer();motion[0]=u;motion[0x80/4]=d.Layer()==4?2:3;
        Word(u+0x858)=d.nav?P(&api):0;Word(u+0x864)=d.transport?P(&api):0;
        if (d.agent && d.type!=24 && d.type!=25) Word(u+0x768)=P(agent);
        if (d.group) agent[0x44/4]=P(control);
        Byte(c+0x120)=1;Byte(c+0x121)=d.queued;
        Word(c+0x98)=d.type;
        float q[4]{0.25f,-1,3,5};
        std::memcpy(reinterpret_cast<void*>(c+0x48),q,16);
        std::memcpy(reinterpret_cast<void*>(c+0xb8),d.second,12);
        std::memcpy(reinterpret_cast<void*>(c+0x130),d.point,12);
        Word(c+0x124)=d.target==2?2:1;Word(c+0x13c)=~0u;
        if (d.target<2) Word(c+0x128)=actors[d.target].Entity()+4;
        if (d.target==3) { Word(P(blip)+0x190)=0xf0000000;Word(P(blip)+0x2cc)=other+4;Word(c+0x128)=P(blip)+4; }
        slots[0]=c+4;queue[4]=P(slots);queue[5]=queue[6]=P(slots+2);Word(u+0x75c)=P(queue);
        next=P(bp+1);
        if (d.type==9 || d.type==10 || d.type==29) {
            if (d.m!=4) Word(c+0x5c)=next;
            auto category=[](U p,bool match) {
                U set=p+8;
                Word(set+8)=Word(set+20)=set+24;
                Word(set+12)=set+(match?28:24);Word(set+16)=set+32;Word(set+24)=match?2:0;
            };
            category(P(army)+0x1c0,d.m!=3);category(P(bp)+0x578,d.m!=2);
            category(u+0x698,d.m==5);
            String(P(bp)+8,"actor");String(next+8,"next");
            String(P(bp)+0x5e0,d.to);String(next+0x634,d.seed);String(next+0x5fc,d.from);
        }
        if (d.type==43 || d.type==45) {
            blueprint32::Run(vm,d.Script());
            Call(0x46f8c0,{},{vm.Get(),P("data")});
            Call(0x46f450,{0,c+0x168},{P(vm.wrapper),U(-1)});
            Call(0x426690,{},{vm.Get(),1});
            Word(u+0x5b8)=P(info);Word(u+0x5bc)=P(info+14);
            info[0]=0x1361d10;info[1]=P(ability);info[2]=info[3]=~0u;info[5]=d.m!=3;
            String(P(ability)+8,"one");String(P(ability)+0x64,"one");
        }
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{base,u,sim,0});
    }

    void Run() {
        U root=d.type==43 || d.type==45?0:base;
        U out=Call(0x6d3f30,{},{root,owner,command});
        Show(out?out==base?1:2:0);
        if (out && out!=base) {
            switch (Word(out)) {
            case 0x1369d9c: Show(0x6eb010);Words(out+0x58,2);Show(Byte(out+0x69));break;
            case 0x1369e00: Show(0x6eb8e0);Words(out+0x54,2);break;
            case 0x13698b8: Show(0x6d63c0);Target(out+0x34);Show(Word(out+0x58));break;
            case 0x1369904: Show(0x6d73f0);Unit(Word(out+0x34)-4);break;
            case 0x1369950: Show(0x6d7cc0);Unit(Word(out+0x34)-4);Word(out+0x24)=4;break;
            case 0x13699c0: Show(0x6da540);Show(Word(out+0x44));
                Show((Word(out+0x3c)-Word(out+0x38))/28);Show(Byte(out+0x49));break;
            default: std::abort();
            }
            Check(!root || thread[4]==out);
            Word(owner+0x858)=0;
            Call(Word(Word(out)),{0,out},{1});
        }
        Show(Byte(owner+0x1a9));Show(Byte(owner+0x18e));Show(motion[0x74/4]);
        Show(Byte(owner+0x363));Show((Word(command+0x104)-Word(command+0x100))/4);
        if (!root) Call(0x41f710,{0,command+0x168});
        parent.Drop();Call(0x408570,{},{P(thread)});
        Word(0x18ca52c)=0;
    }
};
} // namespace cmdroutes
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    int result=cmdroutes::Cases<cmdroutes::Original>(argc,argv);
    for (unsigned f:{0x10ae3c0,0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}
