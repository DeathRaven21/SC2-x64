#include "unit_types.h"
#include "command_queue.h"
#include "script_task.h"
#include "spatial_entities.h"
#include "../acquire_fixture.h"

namespace acquire {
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
    U methods[51]{},category[8]{},bits{},associated[0x800/4]{};
    const Data& d;
    static U __thiscall LookupCategory(Rules* self,const char* name) {
        self->bits=self->d.categories[Category(name)];
        return P(self->category);
    }
    static U __thiscall FindUnit(Rules* self,reftest::Text* key) {
        bool found=!std::strcmp(reftest::Data(*key),"a/b");
        Show(0xf0+found);
        return found?P(self->associated):0;
    }
    explicit Rules(const Data& data) : vt(methods),d(data) {
        methods[50]=P(reinterpret_cast<void*>(LookupCategory));
        methods[15]=P(reinterpret_cast<void*>(FindUnit));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
        associated[0]=0x135aef0;associated[0x7b4/4]=d.canLoad;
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
struct Dispatch {
    U* vt;
    static void __thiscall Wake(Dispatch*) { Show(0xd0); }
    Dispatch() { static U ops[]{0,P(reinterpret_cast<void*>(Wake))};vt=ops; }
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
struct Original {
    const Data& d;
    script32::State vm;
    Rules rules;
    Army armies[2];
    Dispatch dispatch;
    EntityDB entities;
    spatial32::Space space{64,64};
    alignas(8) U raw[0xb70/4]{},dbdata[0xcd0/4]{},bp[count][0x900/4]{},task[10]{};
    U sim=P(raw),db=P(dbdata),heights[3]{0,65,65},map[6]{P(heights),0,0,0,64,64};
    unit32::Unit units[nUnits];
    unit32::Entity props[2];
    U u=units[0].Obj(),items[count]{},created[2]{};
    cmdqueue32::Queue queue{u};

    static void Init() {
        taskcounts32::Prepare();bvser32::Redirect();spatial32::Prepare();
        for (U fn:{0xb5ec70,0x409980,0x409ab0,0x65b6d0,0x4fbff0,0x7f6240}) Call(fn);
        unit32::Register();Call(0x1069950);Call(0x1069ef0);
        VerifyField("Build","RepairTargetCheckInterval",0x384);
        VerifyField("Economy","MaxBuildDistance",0x528);
        VerifyField("Physics","SkirtSizeX",0x78c);
        VerifyField("Physics","SkirtSizeZ",0x790);
        for (U fn:{0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,0x107cb80,0x107cc50,
                  0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(fn);
    }
    explicit Original(const Data& data) : d(data),rules(data) {
        Word(0x18ca52c)=sim;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8d0)=P(map);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x928)=P(&space);Word(sim+0x9cc)=P(&entities);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,d.Scripts());
        for (U i=0;i<2;++i) {
            Word(P(armies+i)+8)=i;
            if (!i || d.Bit(0)) armies[i].bits[1]|=1<<i;
            if (!i && d.enemy) armies[i].bits[2]|=2;
            auto p=props[i].Obj();
            Call(0x4fb060,{},{p});unit32::SetupEntity(p);Word(p)=0x137bf74;
            scripttask32::Attach(vm,p,i?"two":"one");
        }
        auto a=P(armies);
        Word(a+0x1f4)=d.Bit(1);Word(a+0x1f8)=Bits(d.Bit(2)?7.f:30.f);
        Word(a+0x1ec)=Word(a+0x1f0)=Bits(32.f);
        for (U i=0;i<count;++i) {
            auto e=items[i]=i<nUnits?units[i].Entity():props[i-nUnits].Obj();
            auto b=P(bp[i]);
            entities.items[i].value=e;
            Word(b)=0x135aef0;Word(b+0x5c)=32+i;
            Word(e+0x190)=Id(i);Word(e+0x194)=b;Word(e+0x1a4)=sim;
            if (i<nUnits) {
                auto p=e-8;
                Word(b+0x384)=Bits(d.delay);
                Word(b+0x78c)=Bits(d.size[i][0]);Word(b+0x790)=Bits(d.size[i][1]);
                Word(b+0xdc)=0x302;Word(b+0x528)=Bits(2.f);
                Word(p+0x1b0)=P(armies+d.team[i]);
                Word(p+0x690+0x78)=Bits(d.reach);Word(p+0x690+0xa8)=d.caps;
                Byte(p+0x690+0xb6)=!d.Has(i,8);Byte(p+0x690+0xb4)=1;
                Word(p+0x310)=d.weights[i];
                Word(e+0x88)=d.Has(i,0)?2:0;Byte(p+0x18c)=d.Has(i,1);
                Byte(p+0x18d)=i?d.Has(i,2):d.dying;
                if (d.Has(i,3)) Word(p+0x774)=u+4;
                if (i) {
                    Word(p+0x318)=(U(d.Has(i,5))<<15)|(U(d.Has(i,6))<<17);
                    Word(p+0x31c)=U(d.Has(i,4))<<22;
                } else if (d.stopped) Word(p+(d.Bit(4)?0x318:0x31c))=1u<<(d.Bit(4)?16:13);
                std::memcpy(reinterpret_cast<void*>(p+0x94),d.hp[i],8);
                Word(p+0xdc)=Bits(d.Has(i,7)?.7f:1.f);
            } else if (i==nUnits+1 && d.Bit(5)) {
                Word(e+0x14c)=16;
            }
            auto* pos=d.pos[i];
            float box[]{pos[0],pos[1],pos[2],pos[0]+1,pos[1]+1,pos[2]+1};
            space.Add(e,i<nUnits?0x100:0x200);
            space.Update(e,pos,box);
        }
        Word(u+0x75c)=P(&queue);Word(u+0x84c)=P(&dispatch);
        if (d.attached) Word(u+0x1f4)=items[1]+4;
        if (d.Bit(6)) Word(u+0x77c)=units[1].Obj()+4;
        Check(Call(0x659050,{},{P(task),0,u})==P(task));
    }
    void Survey() {
        U blank[10]{};
        Check(Call(0x658f60,{},{P(blank)})==P(blank) && !blank[7] && !Byte(P(blank)+0x24));
        Call(0x659000,{},{P(blank)});
        for (U i=0;i<nUnits;++i) Check(Call(0x6575c0,{units[i].Obj()})==d.weights[i]);
        Show(Call(0x659220)&255);Show(Call(0x6590e0)&255);
        for (auto& candidate:units) Show(Call(0x659220,{0,0,0,0,candidate.Obj()})&255);
        for (auto& p:props) Show(Call(0x6590e0,{0,p.Obj()})&255);
    }
    void Tick(U pass) {
        for (U i=1;i<nUnits;++i) {
            auto p=units[i].Obj();
            Word(p+0x94)=Bits(d.Healthy(pass)?d.hp[i][1]:d.hp[i][0]);
            Word(p+0xdc)=Bits(d.Healthy(pass)?1.f:d.Has(i,7)?.7f:1.f);
        }
        Show(Call(0x659390,{0,P(task)}));Show(Byte(P(task)+0x24));Show(queue.values.Size());
        Show(Word(sim+0x9d8));
        U cmd=queue.values.Size()?queue.values.At(0):0;
        if (cmd) {
            auto type=Word(cmd+0x98),id=Word(cmd+0xa0);
            Show(type);Show(id);
            cmd32::Command order(type);
            order.values[4]=1;order.values[5]=id;
            for (U n:{1,2}) {
                U selected[]{items[0],items[1]},link[2]{};
                Show(Call(0x7fd000,{},{P(&order),u,1,P(link),P(link),P(selected),P(selected+n),
                    P(selected+2),P(selected),0,0,0,0})&255);
            }
            if (!pass || created[0]!=cmd) created[pass]=cmd;
        }
    }
    void Finish() {
        Call(0x7fafc0,{},{P(&queue)});
        for (auto cmd:created) if (cmd) Call(0x7f3070,{0,cmd},{1});
        Check(!Word(db+12));
        U state[4]{};Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(state)});
        for (U x:state) Show(x);
        for (auto e:items) space.Remove(e);
        for (auto& p:props) Call(0x4fb400,{},{p.Obj()});
        Call(0x659000,{},{P(task)});
        Call(0x7eb9a0,{},{db});Word(0x18ca52c)=0;
    }
};
} // namespace acquire

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    int result=acquire::Cases<acquire::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return result;
}
