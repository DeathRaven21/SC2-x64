#include "script_task.h"
#include "command_queue.h"
#include "entity_catch.h"
#include "../unitdeath_fixture.h"

namespace unitdeath {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U active,slot;
static U __thiscall Value(U p) { return p+4; }
static int __cdecl Move(void* to,U n,const void* src,U size) {
    Check(size<=n);std::memmove(to,src,size);return 0;
}
static const char* cause;
static bool __stdcall Animate(U owner,const char* name,int a,const char* reason,int b) {
    Check(owner==active && !std::strcmp(name,"Killed") && a==-1 && b==-1 && !std::strcmp(reason,cause));
    Check(Byte(active+0x18d) && Byte(active+0x9b1));Show(0x60+Word(slot));return true;
}
static void __stdcall Lost(U base,U u) { Check(base==0x111 && u==active && Byte(u+0x18d));Show(0x13); }
static void __stdcall Remove(U p,U id) { Check(id==12 && Word(p)==1);Word(p)=0; }
struct Rules {
    U* vt;
    U f[51]{},category[8]{},bits=0;
    bool flags[2]{};
    static U __thiscall Lookup(Rules* self,const char* name) {
        U k=Category(name);Show(0x40+k);self->bits=self->flags[k]?1u<<9:0;
        return P(self->category);
    }
    static U __thiscall Pack(Rules*,U key) {
        Show(0x50);return !std::strcmp(reinterpret_cast<char*>(key+4),"pack")?1:0;
    }
    static U __thiscall Raw(Rules*,U key) {
        Show(0x51);return !std::strcmp(reinterpret_cast<char*>(key+4),"raw")?2:0;
    }
    Rules():vt(f) {
        f[41]=P(reinterpret_cast<void*>(Raw));f[42]=P(reinterpret_cast<void*>(Pack));
        f[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Army {
    U* vt;
    U pad[0x200/4]{},methods[32]{},brain[56]{},data[11]{},bits=0,location=1;
    static U __thiscall GetStats(Army* a) { Show(0x20+Word(P(a)+8));return P(a->data); }
    static U __thiscall GetBrain(Army* a) { Show(0x30);return P(a->brain); }
    static U __thiscall GetMap(Army* a) { return P(&a->location); }
    Army():vt(methods) {
        methods[6]=P(reinterpret_cast<void*>(GetMap));
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[21]=P(reinterpret_cast<void*>(GetStats));methods[31]=0x80f1d0;
        Word(P(this)+0x128)=P(&bits);Word(P(this)+0x12c)=P(&bits)+4;
        Check(Call(0x80ae40,{},{P(data),0})==P(data));
    }
    ~Army() {
        Call(0x8119a0,{0,0,0,0,P(data)+0x20});Call(0x80af00,{P(data)+0x14});Call(0x80aed0,{0,0,0,0,P(data)});
    }
    void Trace() {
        for (auto* name:stats) {
            U p=Call(0x64f9a0,{},{P(data),P(name),0});
            Show(p?Word(p+0x24):0);Show(p && Word(p+0xb0)?Word(Word(Word(p+0xac))+16):0);
        }
    }
};
struct Parts {
    U* vt;
    U methods[16]{};
    static void __thiscall Halt(Parts*) { Show(0x10); }
    static void __thiscall Detach(Parts*,U u) { Check(u==active && !Byte(u+0x18d));Show(0x11); }
    static U __thiscall All(Parts*,U p,U mode) {
        Check(mode && Byte(active+0x18d));Show(0x12);
        Word(p)=Word(p+4)=p;
        Word(p+8)=Word(p+12)=Word(p+20)=p+24;Word(p+16)=p+40;
        return p;
    }
    Parts():vt(methods) {
        methods[11]=P(reinterpret_cast<void*>(Halt));
        methods[14]=P(reinterpret_cast<void*>(Detach));methods[15]=P(reinterpret_cast<void*>(All));
    }
};
struct Original {
    const Sample& q;
    script32::State vm;
    Rules rules;
    Army army[2];
    unit32::Unit actors[5];
    U u=actors[0].Obj(),e=u+8,sim[0xb70/4]{},s=P(sim),map[6]{0,0,0,0,16,16};
    U bp[0x900/4]{0x135aef0},b=P(bp),children[2]{},clips[4]{};
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    Parts parts;
    cmdlist32::Command queued[3];
    cmdqueue32::Queue queue{u},alt{u};
    cmdlist32::Command cmd;
    cmdlist32::Immediate list{u};
    explicit Original(const Sample& data):q(data) {
        active=u;cause=q.reason;
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);
        rules.flags[0]=q.command;rules.flags[1]=q.experimental;
        Word(b+0x5c)=9;Word(b+0x520)=Bits(33.25f);Word(b+0x524)=Bits(12.75f);
        Word(b+0x6ac)=5;Word(b+0x690)=q.mode;Word(b+0x67c)=17;
        Word(b+0x68c)=5;Word(b+0x654)=Bits(10);Byte(b+0x680)=1;
        Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values)+4;
        Word(0x18dd01c+12)=0;var[1]=q.noDamage;Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Word(P(army+1)+8)=1;if (q.enemy) army[0].bits=2;
        Check(!vm.Run(script));Check(!vm.Run(q.setup.c_str()));
        for (U i=0;i<5;++i) {
            U a=actors[i].Obj();
            Call(0x4fb060,{},{a+8});unit32::SetupEntity(a+8,true);
            scripttask32::Attach(vm,a+8,roles[i]);
            Word(a+0x19c)=b;Word(a+0x1b0)=P(army+(i==1));Word(a+0x1ac)=s;
            Word(a+0x198)=12+i;Word(a+0x728)=Bits(1.5f);
        }
        U t=actors[2].Obj();
        if ((q.link&1)||q.link==4) { Word(u+0x77c)=t+4;Word(t+4)=u+0x77c; }
        if ((q.link&2)||q.link==4) {
            Word(e+0x1ec)=t+12;Word(e+0x1f0)=Word(t+12);Word(t+12)=e+0x1ec;
        }
        if (q.link!=4) Word(t+0x864)=P(&parts);
        children[0]=actors[3].Entity();children[1]=actors[4].Entity();
        Word(e+0x1e0)=P(children);Word(e+0x1e4)=P(children+q.children);
        if (q.attacker) Word(u+0x848)=P(&parts);
        if (q.transport) Word(u+0x864)=P(&parts);
        if (q.base) Word(u+0x880)=0x111;
        Word(e+0x8c)=Bits(q.hp);Word(e+0x90)=Bits(120);
        Word(u+0x300)=q.blocked;Word(u+0x724)=Bits(q.factor);
        Word(e+0xa8)=Bits(q.x);Word(e+0xac)=Bits(4);Word(e+0xb0)=Bits(q.z);
        Byte(e+0x185)=q.dead;Byte(e+0x184)=q.building;
        Word(e+0xd4)=Bits(q.progress);Word(u+0x31c)=0x16;
        if (q.animation) Word(u+0x830)=active;
        const char* key="death_normal";
        Call(0x71c610,{0,0,0,0,P(clips)},{0});
        Call(0x71c670,{},{P(clips),P(&key)});
        slot=Call(0x71c8f0,{0,0,0,0,P(clips),P(&key)})+12;
        if (q.loaded) Word(slot)=2;
        if (q.clips) Word(u+0x83c)=P(clips);
        queue.dirty=alt.dirty=false;
        if (q.queue) {
            Word(u+0x75c)=P(&queue);Word(u+0x760)=P(&alt);Word(u+0x764)=P(&list);
            for (U i=0;i<3;++i) {
                U c=queued[i].Addr();
                Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
                Word(c+0x100)=Word(c+0x10c)=c+0x110;
                Word(c+0x108)=c+0x120;Word(c+0x110)=e;Word(c+0x104)=c+0x114;
                Call(0x7f9f00,{},{P(i?&alt:&queue)+8,c});
            }
            list.Push(cmd.Addr());
        }
    }
    ~Original() {
        Call(0x7fafc0,{},{P(&queue)});Call(0x7fafc0,{},{P(&alt)});
        Call(0x71c640,{P(clips)});
        for (U p=Word(u+0x980);p!=Word(u+0x984);p+=4) {
            U record=Word(p),link=Word(record);
            if (link) {
                while (Word(link)!=record) link=Word(link)+4;
                Word(link)=Word(record+4);
            }
            Call(0xbbc8a0,{},{record});
        }
        if (Word(u+0x980)) Call(0xbbc8a0,{},{Word(u+0x980)});
        for (auto& a:actors) Call(0x4fb400,{},{a.Entity()});
        Word(0x18ca52c)=0;
    }
    void Kill() {
        U by=q.killer==3?0:actors[q.killer].Entity();
        Call(0x79aa90,{0,e},{by,P(q.reason),Bits(q.ratio)});
        Trace();
    }
    void Hit(U id,U tick,float amount) {
        Word(s+0x920)=tick;
        Call(0x79e3e0,{0,0,0,0,u},{actors[id].Entity(),Bits(amount),P(q.reason)});
        Show(Word(e+0x8c));Show((Word(u+0x984)-Word(u+0x980))/4);
        for (U p=Word(u+0x980);p!=Word(u+0x984);p+=4) {
            U r=Word(p);
            Show((Word(r)-4-u)/sizeof(actors[0]));Show(Word(r+8));Show(Word(r+12));
        }
        Trace();
    }
    void Trace() {
        Show(Byte(e+0x185)+2*Byte(e+0x186)+4*Byte(u+0x9b1)+8*bool(Word(u+0x77c)));
        Show(Word(u+0x31c));Show(Word(slot));
        Show(queue.dirty+2*alt.dirty);Show(queue.values.Size());Show(alt.values.Size());
        for (auto& c:queued) Show((Word(c.Addr()+0x104)-Word(c.Addr()+0x100))/4);
        Show(list.values.Size());Show(bool(cmd.head));Show(army[0].location);
    }
    void Output() {
        for (auto& a:army) a.Trace();
        for (auto& a:actors) Show(Word(a.Obj()+0x310));
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace unitdeath
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1450a28,0x7a6274,0x7a623c,-24);
    entitycatch32::CheckHandler(0x1450a98,0x7a6001,0x7a6011);
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0xefde0a,reinterpret_cast<void*>(unitdeath::Move));
    HookJump(0x71e470,reinterpret_cast<void*>(unitdeath::Animate));
    HookJump(0x91e380,reinterpret_cast<void*>(unitdeath::Lost));
    HookJump(0x82d260,reinterpret_cast<void*>(unitdeath::Remove));
    int result=unitdeath::Cases<unitdeath::Original>(argc,argv);
    scripttask32::Finish();return result;
}
