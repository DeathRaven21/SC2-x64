#include "unit_types.h"
#include "command_queue.h"
#include "script_task.h"
#include "spatial_entities.h"
#include "../admit_fixture.h"

namespace admit {
using bvser32::Word;
using bvser32::Lookup;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
struct EntityDB {
    struct Node {
        Node *left,*parent,*right;
        U key,value;
        unsigned char color=1,nil=0;
    };
    U proxy=0;
    Node* head;
    U size=count;
    Node items[count]{},end{};
    EntityDB() : head(&end) {
        end.nil=1;end.left=items;end.right=items+count-1;end.parent=items+3;
        for (U i=0;i<count;++i) {
            auto& node=items[i];node.key=Id(i);
            U distance=i==3?2:i%2;
            node.left=distance?items+i-distance:head;
            node.right=distance?items+i+distance:head;
            node.parent=i==3?head:i%2?items+3:items+(i<4?1:5);
        }
    }
};
struct Rules {
    U* vt;
    U methods[51]{},category[12]{},bits{};
    const Data& d;
    static U __thiscall LookupCategory(Rules* self,const char* name) {
        self->bits=self->d.category[Category(name)];
        return P(self->category);
    }
    explicit Rules(const Data& data) : vt(methods),d(data) {
        methods[50]=P(reinterpret_cast<void*>(LookupCategory));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Army {
    U* vt;
    U data[0x210/4]{},methods[48]{},bits[3]{};
    Army() : vt(methods) {
        methods[47]=0x80b870;
        for (U i=0;i<3;++i) {
            auto p=P(this)+8+0xd8+i*32;
            Word(p+8)=P(bits+i);Word(p+12)=P(bits+i+1);
        }
    }
};
static void VerifyField(const char* section,const char* name,int offset) {
    auto* type=reinterpret_cast<reftest::Type*>(Lookup(0x1539c60));
    for (auto* s=type->first;s!=type->end;++s) if (!std::strcmp(s->name,section)) {
        for (auto* f=s->type->first;f!=s->type->end;++f) if (!std::strcmp(f->name,name)) {
            if (s->offset+f->offset!=offset) std::fprintf(stderr,"%s %x\n",name,s->offset+f->offset);
            Check(s->offset+f->offset==offset);
            return;
        }
    }
    std::fprintf(stderr,"missing field %s.%s\n",section,name);std::abort();
}
struct Transport {
    U* vt;
    U index,allowed;
    static bool __thiscall CanLoadUnit(Transport* self,U unit) {
        Show(0x200+self->index);Show(Word(unit+0x198));
        return self->allowed;
    }
    Transport() {
        static U table[11]{};
        table[10]=reinterpret_cast<U>(&CanLoadUnit);vt=table;
    }
};
struct Original {
    const Data& d;
    script32::State vm;
    Rules rules;
    Army armies[2];
    EntityDB entities;
    Transport transport[nUnits];
    unit32::Unit actors[nUnits];
    alignas(8) U raw[0xb70/4]{},bp[count][0x900/4]{},prop[0x300/4]{},blip[0x300/4]{};
    U sim=P(raw),u=actors[0].Obj(),items[count]{},map[6]{},heights[3]{0,65,65};
    U nav[40]{},group[24]{},owner=P(group);
    U grid[4]{},row=P(grid),handles[2]{P(&row),P(&row)};
    U path[5]{0,P(handles),P(handles+2),P(handles),P(handles+2)},manager=P(path);
    unsigned char costs[64*64]{};
    cmdlist32::Command seed;
    cmdqueue32::Queue queue{u};

    static void Init() {
        taskcounts32::Prepare();bvser32::Redirect();spatial32::Prepare();
        for (U fn:{0xb5ec70,0x409980,0x409ab0,0x65b6d0,0x4fbff0,0x7f6240}) Call(fn);
        unit32::Register();Call(0x1069950);Call(0x1069ef0);
        VerifyField("Build","BuildClearsCommandQueue",0x3d0);
        VerifyField("Build","BuildSingle",0x3d1);
        VerifyField("Air","CanFly",0x2d6);
        VerifyField("General","Environmental",0x694);
        VerifyField("General","UpgradesTo",0x5e0);
        VerifyField("General","UpgradesFrom",0x5fc);
        VerifyField("General","UpgradesFromBase",0x618);
        VerifyField("General","SeedUnit",0x634);
        auto* type=reinterpret_cast<reftest::Type*>(Lookup(0x1539c60));
        bool found=false;
        for (auto* a=type->first;a!=type->end;++a) if (!std::strcmp(a->name,"AI"))
            for (auto* b=a->type->first;b!=a->type->end;++b) if (!std::strcmp(b->name,"Attacker"))
                for (auto* c=b->type->first;c!=b->type->end;++c)
                    if (!std::strcmp(c->name,"IgnoreAlliances")) found=a->offset+b->offset+c->offset==0x22c;
        Check(found);
        for (U fn:{0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,0x107cb80,0x107cc50,
                  0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(fn);
    }

    static void String(U p,const char* value) {
        U n=std::strlen(value);
        Check(n<16);std::memcpy(reinterpret_cast<void*>(p+4),value,n+1);
        Word(p+20)=n;Word(p+24)=15;
    }
    static void Set(U p) {
        Word(p)=Word(p+4)=p;
        Word(p+8)=Word(p+12)=Word(p+20)=p+24;Word(p+16)=p+40;
    }
    explicit Original(const Data& x) : d(x),rules(x) {
        Word(0x18ca52c)=sim;Byte(0x18ca50d)=0;
        map[0]=P(heights);map[4]=map[5]=64;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8d0)=P(map);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9cc)=P(&entities);Word(sim+0x92c)=P(&manager);
        grid[0]=64+(64<<16);grid[3]=P(costs);
        if (d.Bit(8)) std::memset(costs,254,sizeof costs);
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,Script());blueprint32::Run(vm,d.Configure());
        for (U i=0;i<2;++i) {
            Word(P(armies+i)+8)=i;armies[i].bits[1]=d.ally;armies[i].bits[2]=d.enemy;
        }
        Word(P(armies)+0x1f4)=d.Bit(7);Word(P(armies)+0x1f8)=Bits(1);
        for (U i=0;i<5;++i) {
            auto e=items[i]=i<nUnits ? actors[i].Entity() : i==3?P(prop):P(blip);
            entities.items[i].value=e;
            U b=P(bp[i]);Word(b)=0x135aef0;Word(b+0x5c)=32+i;
            if (i<nUnits) {
                Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
                scripttask32::Attach(vm,e,TableName(i));
                U p=e-8;
                Set(p+0x7b0);Set(p+0x7f0);
                transport[i].index=i;transport[i].allowed=(d.allowed>>i)&1;
                if (d.transports>>i&1) Word(p+0x864)=P(transport+i);
                if (d.motions>>i&1) Word(p+0x758)=1;
                Byte(p+0x18c)=(d.busy>>i)&1;Byte(p+0x18d)=(d.dead>>i)&1;
                Word(p+0x154)=(d.submerged>>i&1)?2:1;
                Word(p+0x1b0)=P(armies+U(i!=0));
                Word(p+0x690+0xa8)=d.caps;
                for (U k=0;k<3;++k) Byte(p+0x690+0xb4+k)=(d.attributes>>k)&1;
                Byte(b+0x22c)=d.Bit(0);Byte(b+0x2d6)=d.Bit(1);
                Byte(b+0x3d0)=d.Bit(4);Byte(b+0x3d1)=d.Bit(5);Byte(b+0x694)=d.Bit(6);
                // Economy's post-load category cache at +0x578 is not reflected.
                auto set=b+0x580;
                Word(set+8)=Word(set+20)=set+24;Word(set+12)=set+(d.buildable[i]?28:24);
                Word(set+16)=set+32;Word(set+24)=d.buildable[i];
            } else {
                Word(e)=i==3?0x137bf74:0x136715c;
                if (i==4 && !d.Bit(9)) Word(e+0x2cc)=actors[1].Obj()+4;
                Word(e+0x14c)=d.Bit(10)?16:1;
            }
            Word(e+0x190)=Id(i);Word(e+0x194)=b;Word(e+0x1a4)=sim;
            std::memcpy(reinterpret_cast<void*>(e+0xa8),d.origin,12);
        }
        U a=P(bp[0]),next=P(bp[5]),old=P(bp[6]);
        Word(next)=Word(old)=0x135aef0;
        String(a+8,"actor");String(next+8,"next");String(old+8,d.queued);
        String(a+0x5e0,d.to);String(a+0x618,d.actorBase);
        String(next+0x5fc,d.from);String(next+0x618,d.base);String(next+0x634,d.seed);
        Word(u+0x75c)=P(&queue);queue.dirty=false;
        if (d.Bit(11)) Word(u+0x848)=1;
        Word(u+0x358)=d.mode;Word(u+0x35c)=d.path;
        Word(u+0x318)=d.Bit(2)<<5;Word(u+0x31c)=d.Bit(3)<<13;
        Word(u+0x690+0x9c)=Word(u+0x690+0xa0)=Bits(d.limit);
        Word(u+0x768)=P(nav);
        if (d.bonus) {Word(P(nav)+0x44)=P(&owner);Word(P(group)+0x58)=Bits(d.bonus);}
        if (d.attached) Word(u+0x77c)=actors[d.attached].Obj()+4;
        if (d.tether) {
            Call(0x799cb0,{},{actors[1].Obj(),u});Call(0x799d70,{0,0,0,0,u},{actors[1].Obj()});
            Byte(actors[1].Obj()+0x9b2)=0;
        }
        U c=P(&seed);
        Word(c+0x98)=d.oldType;Word(c+0x5c)=old;
        Word(c+0x160)=actors[1].Obj()+4;Word(c+0xa0)=Id(d.target)+(d.repeat?0:1);
        std::memcpy(reinterpret_cast<void*>(c+0xa4),d.repeat?d.pos:d.prior,12);
        Set(c+0xf8);
        for (U j=0;j<nUnits;++j) if (d.participants>>j&1) {
            U e=Word(c+0x104);Word(e)=items[j];Word(c+0x104)=e+4;
        }
        for (U k=0;k<d.queueCount;++k) Call(0x7f9f00,{},{P(&queue)+8,c});
    }
    void Run() {
        cmd32::Command order(d.type);
        order.values[4]=d.targetType;order.values[5]=Id(d.target);
        std::memcpy(order.values+6,d.pos,12);
        if (d.type==29 && !d.Bit(12)) order.values[20]=P(bp[5]);
        U selected[4]{},link[2]{},n=0;
        for (U j=0;j<nUnits;++j) if (d.selection>>j&1) selected[n++]=items[j];
        Show(Call(0x7fd000,{},{P(&order),u,U(d.clear),P(link),P(link),P(selected),P(selected+n),
            P(selected+4),P(selected),0,0,0,0})&255);
        Show(queue.values.Size());Show(queue.dirty);Show(Byte(u+0x18e));
        U p=actors[1].Obj();
        Show(Byte(p+0x9b2));Show(bool(Word(p+0x79c)));Show(bool(Word(p+0x7dc)));
        Check(vm.Top()==0);
        Call(0x46f8c0,{},{vm.Get(),P("log")});
        std::printf("%s",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        if (Word(p+0x79c)) Call(0x799cb0,{},{p,0});
        if (Word(p+0x7dc)) Call(0x799d70,{},{p});
        Call(0x7fafc0,{},{P(&queue)});
        for (auto& actor:actors) Call(0x4fb400,{},{actor.Entity()});
        Word(0x18ca52c)=0;
    }
};
} // namespace admit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    int rc=admit::Cases<admit::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return rc;
}
