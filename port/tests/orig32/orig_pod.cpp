#include "command_build.h"
#include "spatial_entities.h"
#include "script_task.h"
#include "../pod_fixture.h"

namespace pod {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U* vt=methods;
    U methods[51]{},data[10]{};
    const Data* t=nullptr;
    static U __thiscall Match(Rules* self,const char* name) {
        self->data[8]=self->t->Mask(name);
        return P(self->data);
    }
    Rules() {
        methods[50]=P(reinterpret_cast<void*>(Match));
        data[4]=P(data+8);data[5]=P(data+9);data[6]=P(data+10);data[7]=data[4];
    }
};

struct Transport {
    U* vt=methods;
    U methods[25]{};
    const Data& d;
    U pod;
    static void __thiscall Plan(Transport* t,U set,float x,float z) {
        Check(Word(set+12)-Word(set+8)==4 && Word(Word(set+8))==t->pod+8);
        Show(0xa1);Show(Bits(x));Show(Bits(z));
    }
    static void __thiscall Remove(Transport* t,U u,bool force) { Check(u==t->pod && force);Show(0xa2); }
    static void __thiscall Detach(Transport* t,U u) { Check(u==t->pod);Show(0xa3); }
    static bool __thiscall Reserve(Transport* t,U u,int index) {
        Check(u==t->pod && index==-1);Show(0xa4);return t->d.Reserve();
    }
    static bool __thiscall Attach(Transport* t,U u) { Check(u==t->pod);Show(0xa5);return t->d.n&32; }
    static Point* __thiscall Position(Transport* t,Point* p,U u) {
        Check(u==t->pod);Show(0xa6);*p=t->d.Goal();return p;
    }
    static Point* __thiscall Direction(Transport* t,Point* p,U u) {
        Check(u==t->pod);Show(0xa7);*p=t->d.Direction();return p;
    }
    Transport(const Data& d,U u):d(d),pod(u) {
        methods[5]=P(reinterpret_cast<void*>(Plan));
        methods[6]=P(reinterpret_cast<void*>(Remove));
        methods[12]=P(reinterpret_cast<void*>(Reserve));
        methods[13]=P(reinterpret_cast<void*>(Attach));
        methods[14]=P(reinterpret_cast<void*>(Detach));
        methods[22]=P(reinterpret_cast<void*>(Position));
        methods[24]=P(reinterpret_cast<void*>(Direction));
    }
};
struct Original {
    const Data& d;
    static inline Original* current=nullptr;
    Rules rules;
    spatial32::Space world{32,32};
    U sim[0xb70/4]{0x1381b24},map[0x1578/4]{0,0,0,0,32,32};
    U army[0x400/4]{0x137c9bc},bp[2][0x980/4]{},s=P(sim);
    U vtable[72]{};
    unit32::Unit pod,platform,items[3];
    unit32::Entity prop;
    U u=pod.Obj(),v=platform.Obj(),motion[0x1f0/4]{u},m=P(motion);
    Transport transport;
    cmdlist32::Command first,second;
    U queue[12]{},entries[4]{first.Addr()+4,0,second.Addr()+4,0};
    U stage[5]{},thread[7]{},task=0;
    command32::Task parent{};
    static void Init() {
        cmdbuild32::Register();
        spatial32::Prepare();
        for (U f:{0x10671e0,0x1073ab0}) Call(f);
        Check(Word(0x18da02c)==Bits(__builtin_inff()));
        Word(0x193d3cc)=1;
        HookJump(0x6f1e50,reinterpret_cast<void*>(Reclaim));
    }
    static void Finish() { cmdbuild32::Finish(); }
    U Id(U unit) const {
        if (!unit) return 0;
        for (U i=0;i<3;++i) if (items[i].Obj()==unit) return 1+i;
        std::abort();
    }
    static void __cdecl Reclaim(U p,U* target) {
        Check(p==P(&current->parent));Show(0xb1);Show(current->Id(target[1]-12));
    }
    static void __thiscall Kill(void* entity,U source,const char* kind,float amount) {
        Check(P(entity)==current->u+8 && !source && !*kind && !amount);
        Show(0xb2);
    }
    void Add(U obj) {
        Point p;
        std::memcpy(&p,&Word(obj+0xb0),12);
        Point bounds[]{{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}};
        world.Add(obj+8,0x100);
        std::memcpy(&Word(obj+8+0x24c),bounds,sizeof bounds);
        world.Update(obj+8,&p,bounds);
    }
    explicit Original(const Data& d):d(d),transport(d,u) {
        current=this;
        rules.t=&d;
        Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(map);Word(s+0x928)=P(&world);
        Word(0x18ca52c)=s;
        std::memcpy(vtable,reinterpret_cast<void*>(Word(u+8)),sizeof vtable);
        vtable[36]=P(reinterpret_cast<void*>(Kill));Word(u+8)=P(vtable);
        bp[0][0]=bp[1][0]=0x135aef0;
        bp[1][0x5c/4]=1;bp[0][0x260/4]=Bits(12);
        for (U obj:{u,v,items[0].Obj(),items[1].Obj(),items[2].Obj()}) {
            Word(obj+0x19c)=P(bp[obj==v]);Word(obj+0x1ac)=s;Word(obj+0x1b0)=P(army);
        }
        Word(u+0x75c)=P(queue);queue[4]=P(entries);queue[5]=P(entries)+(d.Next()?16:8);
        for (U c:{first.Addr(),second.Addr()}) Word(c+0x34)=Word(c+0x38)=c+0x34;
        if (!d.Fixed()) Word(u+0x758)=m;
        if (!d.NoTransport()) Word(v+0x864)=P(&transport);
        if (!d.Missing()) Call(0x630860,{u+0x774,0,0,0,v});
        if (d.Attached()) Call(0x630860,{u+0x77c,0,0,0,v});
        if (d.Focus()) Word(v+0x78c)=(d.NonUnit()?prop.Obj():items[0].Entity())+4;
        Byte(u+0x18d)=d.Dead();Byte(u+0x1a9)=d.Destroyed();Byte(v+0x18d)=d.PlatformDead();
        Word(u+0x154)=d.Land()?1:16;
        Word(u+0x318)=d.Flags();Word(u+0x314)=d.Disabled()?16:0;
        Byte(u+0x360)=d.Automatic();
        Word(v+0x318)=d.Action();
        Word(u+0xb0)=Bits(8);Word(u+0xb4)=Bits(2);Word(u+0xb8)=Bits(10);
        Word(v+0xb0)=Bits(9);Word(v+0xb4)=Bits(1);Word(v+0xb8)=Bits(12);
        Point velocity=d.Velocity();
        Word(v+0xcc)=Bits(9-velocity.x);Word(v+0xd0)=Bits(1-velocity.y);Word(v+0xd4)=Bits(12-velocity.z);
        Word(v+0xd8)=Bits(1);Word(m+0x5c)=Bits(-2);
        if (d.Station()) Add(u);
        for (U i=0;i<3;++i) {
            U w=items[i].Obj();
            Point point=d.Candidate(i);
            std::memcpy(&Word(w+0xb0),&point,12);std::memcpy(&Word(w+0xcc),&point,12);
            Word(w+0x94)=Bits(d.Damage(i)?5:10);Word(w+0x98)=Bits(10);
            Word(w+0x318)=d.Low(i);
            if (!i) {
                if (d.Near()==2) Byte(w+0x18c)=1;
                if (d.Near()==3) Byte(w+0x18d)=1;
                if (d.Near()==6) Word(w+0xcc)=Bits(point.x+.125f);
                if (d.Near()==8) Word(w+0x31c)=1u<<12;
                if (d.FocusChild()) Word(w+0x78c)=items[2].Entity()+4;
            }
            if (d.Station() && i<2) Add(w);
        }
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,s,0});
        task=Call(d.Dock()?0x6f0870:0x6ef820,{},{P(&parent)});
        Check(Word(task)==(d.Dock()?0x1369f84u:0x1369f38u) && thread[4]==task);
        Check(Word(task+0x28)==P(&parent.result));
    }
    ~Original() {
        if (d.Station()) for (U e:{u+8,items[0].Entity(),items[1].Entity()}) world.Remove(e);
        parent.Drop();Call(0x408570,{},{P(thread)});
        Word(0x18ca52c)=0;current=nullptr;
    }
    void State() {
        if (task) {
            Check(Word(task+0x30)==P(&parent));
            if (!d.Dock()) Show(Call(0x6efa30,{task})&255);
            Show(Word(task+0x24));Show(Word(task+0x34)==v+4);
        }
        Show(parent.result);Show(Word(u+0x318));
        Show(Word(m+0x88));Show(Word(m+0x5c));Show(Byte(m+0x8c));
        for (U i=0;i<6;++i) Show(Word(m+0x18+i*4));
    }
    bool Step() {
        U delay=Call(d.Dock()?0x6f08d0:0x6effa0,{0,task});
        Show(delay);
        U child=thread[4];
        if (child!=task) {
            if (Word(child)==0x1369d9c) {
                Check(Word(child+0x54)==task);
                Show(0xb3);Show(Word(child+0x58));Show(Word(child+0x5c));Show(Word(child+0x70));
                Call(0x6eadb0,{0,child},{1});
            } else {
                Check(Word(child)==0x13691b0 && Word(child+0x28)==P(&parent.result));
                U t=Word(child+0x58);
                Show(0xb4);Show(Id(t?t-4:0));Show(Byte(child+0x75));
                Call(0x6c39f0,{0,child},{1});
            }
            Check(thread[4]==task);
        }
        return delay!=U(-1);
    }
    void Close() {
        Call(d.Dock()?0x6f0620:0x6ef5d0,{0,task},{1});task=0;
        Check(thread[4]==P(&parent));
        State();
        Call(0x630860,{u+0x774});Call(0x630860,{u+0x77c});
        Check(!Word(v+4));
    }
};
} // namespace pod
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return pod::Cases<pod::Original>(argc,argv);
}
