#include "command_build.h"
#include "script_task.h"
#include "../guardassist_fixture.h"

namespace assist {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt=methods;
    U methods[51]{},data[10]{};
    const Trial* t=nullptr;
    static U __thiscall Match(Rules* self,const char* name) {
        self->data[8]=self->t->Mask(name);
        return P(self->data);
    }
    Rules() {
        methods[50]=P(reinterpret_cast<void*>(Match));
        data[4]=P(data+8);data[5]=P(data+9);data[6]=P(data+10);data[7]=data[4];
    }
};
struct Builder {
    U* vt=methods;
    U methods[24]{},site=0;
    static U __thiscall Near(Builder* self,U* p) { Show(0x70);*p=0xe0009;return self->site; }
    static void __thiscall Remove(Builder*,const U* p) { Check(*p==0xe0009);Show(0x71); }
    Builder() {
        methods[21]=P(reinterpret_cast<void*>(Remove));
        methods[23]=P(reinterpret_cast<void*>(Near));
    }
};
struct Guns {
    U* vt=methods;
    U methods[15]{},weapons[3][0x110/4]{},focus=0;
    const Trial* t=nullptr;
    static U __thiscall Count(Guns* self) { return self->t->count; }
    static U __thiscall Get(Guns* self,U i) { return P(self->weapons[i]); }
    static U __thiscall Choose(Guns* self,U w,U* list,float range,bool flag) {
        Check(range==20 && !flag && list[1]-list[0]==8);
        auto i=(w-P(self->weapons))/0x110;Show(0x80+i);
        return i==self->t->chosen?self->focus:0;
    }
    Guns() {
        methods[6]=P(reinterpret_cast<void*>(Count));methods[7]=P(reinterpret_cast<void*>(Get));
        methods[14]=P(reinterpret_cast<void*>(Choose));
    }
};
static U parent,guarded,childUnit,childBp;
static void Record(U task,U kind,U e) {
    Check(task==parent);Show(0xa0+kind);Show(e==guarded+8?1:e==childUnit+8?2:0);
}
static void __cdecl Attack(U task,const U* t,U w) {
    Check(!w);Record(task,1,t[1]-4);
}
static void __cdecl Repair(U task,U unit) { Record(task,2,unit+8); }
static void __cdecl Capture(const U* t) { Record(parent,3,t[1]-4); }
static void __cdecl Reclaim(U task,const U* t) { Record(task,4,t[1]-4); }
static void __cdecl Mobile(U task,U bp,const U* p,const U* q,const U* offset) {
    Check(bp==childBp && q[0]==Bits(1) && !q[1] && !q[2] && !q[3] && !offset[0] && !offset[1] && !offset[2]);
    Record(task,5,0);Vec(p);
}
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0x9e0/4]{},bp[3][0x980/4]{},agent[0x70/4]{},armies[2][0x198/4]{};
    U map[0x1578/4]{0,0,0,0,32,32};
    unsigned short samples[33*33]{};
    U heights[7]{P(samples),33,33};
    unit32::Unit unit,ward,child;
    U u=unit.Obj(),v=ward.Obj(),f=child.Obj();
    Guns guns;
    Builder builder;
    cmdlist32::Command cmd;
    U c=cmd.Addr(),slot[2]{c+4},queue[11]{},data[0x9c/4]{},task=P(data);
    Original() {
        Call(0x4fb060,{},{v+8});unit32::SetupEntity(v+8,true);
        Check(!vm.Run(source));scripttask32::Attach(vm,v+8,"ward");
        Call(0x4fb060,{},{f+8});unit32::SetupEntity(f+8,true);
        scripttask32::Attach(vm,f+8,"item");
        parent=task;guarded=v;childUnit=f;childBp=P(bp[2]);
        U link=v+0x7b0;
        Word(link)=Word(link+4)=link;
        Word(link+8)=Word(link+12)=Word(link+20)=link+24;
        Word(link+16)=link+40;
        map[0]=P(heights);sim[0x8d0/4]=P(map);
        armies[1][2]=1;bp[2][0xdc/4]=0x10203;
        sim[0x8cc/4]=P(&rules);
        for (U i=0;i<3;++i) {
            auto a=i==0?u:i==1?v:f;
            bp[i][0x5c/4]=i;
            Word(a+0x19c)=P(bp[i]);Word(a+0x1ac)=P(sim);
        }
        bp[0][0x260/4]=Bits(20);
        Word(u+0x1b0)=Word(v+0x1b0)=P(armies);
        Word(u+0x75c)=P(queue);queue[4]=P(slot);queue[5]=P(slot+2);
        Word(u+0x848)=P(&guns);guns.focus=f+8;
        Word(u+0x8c8)=u+0x8d8;Word(u+0x8cc)=u+0x8e0;Word(u+0x8d8)=f+12;
        Check(Call(0x6e0dc0,{0,0,0,0,task})==task);
        Check(!Word(task+0x1c) && !Byte(task+0x70) && Word(task+0x8c)==~0u);
        Word(task+0x1c)=u;Word(task+0x20)=P(sim);Byte(task+0x70)=1;Word(task+0x78)=v+4;
        Word(v+0xb0)=Bits(12);Word(v+0xb4)=Bits(2);Word(v+0xb8)=Bits(8);
        Word(v+0x198)=1003;
        Word(c+0x98)=17;Word(c+0x34)=Word(c+0x38)=c+0x34;
        Word(c+0xa0)=0xf0000000;
    }
    ~Original() {
        Call(0x630860,{c+0x128});
        Word(task+0x1c)=0;Call(0x6d3e00,{},{task});
        Call(0x4fb400,{},{f+8});Call(0x4fb400,{},{v+8});
    }
    void Step(const Trial& d) {
        rules.t=guns.t=&d;
        Byte(u+0x9af)=d.bypass;
        Word(u+0x738)=d.caps;
        Word(u+0x85c)=d.builder?P(&builder):0;
        builder.site=d.site?P(bp[2]):0;
        for (U i=0;i<3;++i) guns.weapons[i][0x10c/4]=!!(d.enabled&(1u<<i));
        Byte(v+0x18c)=d.building;
        Word(v+0x94)=Bits(d.damaged?5:10);Word(v+0x98)=Bits(10);
        Word(v+0xdc)=Bits(d.partial?.5f:1);
        Word(v+0x154)=d.fly?16:1;
        Word(v+0x318)=d.State();Word(v+0x31c)=d.High();
        Word(v+0x324)=Bits(.75f);
        Byte(v+0x746)=d.repairable;
        Byte(v+0x363)=d.blocked;
        Word(v+0x860)=d.siloBusy?v:0;
        Word(v+0x768)=d.moving?P(agent):0;
        agent[0x28/4]=d.mode;
        Byte(P(bp[1])+0x2d6)=d.fly;
        bp[1][0x740/4]=Bits(d.needsFuel?12:1);
        Word(v+0x78c)=d.focus?f+12:0;
        Word(f+0x1b0)=P(armies+d.foreign);
        Word(f+0x758)=d.childMobile?f:0;
        Word(f+0x94)=Bits(d.childDamaged?5:10);Word(f+0x98)=Bits(10);
        Byte(f+0x18c)=d.childBuilding;
        Byte(f+0x363)=d.childBlocked;
        Word(f+0x31c)=d.childSilo?1u<<12:0;
        Word(f+0x860)=d.childSilo?f:0;
        Check(!vm.Run(d.active?"active=true":"active=false"));
        Word(c+0xa4)=Bits(d.exact?12.f:12.125f);Word(c+0xa8)=Bits(16);Word(c+0xac)=Bits(8);
        Show(Call(0x6e2bc0,{},{task,v})&255);
        Show(Call(0x6e2810,{0,0,0,0,0,task})==f+8);
        U p=0;
        Show(Call(0x6e2990,{0,0,0,0,task},{P(&p)})==P(bp[2]));Show(p&65535);Show(p>>16);
        Show(Call(0x6e2a90,{0,task})==f+8);
        auto target=Call(0x6e2d10,{},{task});
        Show(target==v?1:target==f?2:0);
        Check(!vm.Run("result=tostring(hits)"));
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        Show(U(std::atoi(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})))));
        Call(0x426690,{},{vm.Get(),1});
        Byte(v+0x18d)=d.dead;
        Byte(P(queue)+0x28)=Byte(c+0x149)=0;
        Call(0x7fb310,{0,v+8,0,0,P(queue)});
        Show(Byte(P(queue)+0x28));Show(Byte(c+0x149));Show(Word(c+0x128)==v+12);
        Show(Word(c+0xa0));
        Byte(v+0x18d)=0;
        Byte(P(bp[0])+0x289)=d.repairFirst;
        Call(0x799cb0,{},{u,v});
        Word(task+0x24)=3;
        Show(Call(0x6e42c0,{0,task}));
        Show(Word(task+0x24));
        Show(Word(u+0x31c)&1);Show(Word(u+0x79c)==v+4);
        Call(0x799cb0,{},{u,0});
    }
};
} // namespace assist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x1097ec0}) Call(f);
    HookJump(0x6bc2b0,reinterpret_cast<void*>(assist::Attack));
    HookJump(0x6c4a00,reinterpret_cast<void*>(assist::Repair));
    HookJump(0x6cf220,reinterpret_cast<void*>(assist::Capture));
    HookJump(0x6f1e50,reinterpret_cast<void*>(assist::Reclaim));
    HookJump(0x6c2d80,reinterpret_cast<void*>(assist::Mobile));
    int result=assist::Run<assist::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);
    cmdbuild32::Finish();
    return result;
}