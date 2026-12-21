#include "command_queue.h"
#include "client32.h"
#include "script_state.h"
#include "taskcounts.h"
#include "../orderflow_fixture.h"

namespace orderflow {
using bvser32::Word;
struct Members { U prev,next,first,end,cap,original,inlineValues[4]; };
static bool __cdecl Accept(U order,U unit,U clear,Members selection) {
    std::vector<U> ids;
    for (auto p=selection.first;p!=selection.end;p+=4) ids.push_back(Word(Word(p)+0x190));
    Call(0x62ab00,{0,0,0,0,P(&selection)});
    return Admit(Word(unit+0x198),Word(order+12),clear&255,ids);
}
struct Dispatch {
    U* vt;
    U index;
    static void __thiscall Wake(Dispatch* self) { orderflow::Wake(self->index); }
    Dispatch() { static U slots[]={0,P(reinterpret_cast<void*>(&Wake))};vt=slots; }
};
struct DB {
    struct Node {
        Node *left,*parent,*right;
        U key=0,value=0;
        unsigned char color=1,nil=0;
    };
    U unused=0;
    Node* head=&sentinel;
    U count=nUnits;
    Node sentinel{},nodes[nUnits]{};
    DB() {
        sentinel.nil=1;
        sentinel.left=sentinel.parent=nodes;
        sentinel.right=nodes+nUnits-1;
        for (U i=0;i<nUnits;++i) {
            Node& n=nodes[i];
            n.key=Id(i);n.left=head;
            n.parent=i ? &n-1:head;
            n.right=i+1<nUnits ? &n+1:head;
        }
    }
};

struct Recorder {
    U* vt;
    U cursors[6]{},slots[9]{};
    Recorder() : vt(slots) {
        slots[0]=P(reinterpret_cast<void*>(&Destroy));
        slots[7]=P(reinterpret_cast<void*>(&Write));
        slots[8]=P(reinterpret_cast<void*>(&Flush));
    }
    static void __thiscall Destroy(Recorder*,U flags) { Check(flags==1);std::putchar('X'); }
    static bool __thiscall Write(Recorder*,const char* bytes,U n) { Record(bytes,n);return true; }
    static bool __thiscall Flush(Recorder*) { std::putchar('F');return true; }
};
struct Original {
    script32::State vm;
    alignas(8) U raw[0xb00/4]{},commands[0xcd0/4]{};
    U sim=P(raw),db=P(commands),armies[nUnits][0x200/4]{};
    U terrain[3]{0,65,65},map[6]{P(terrain),0,0,0,64,64},armyVt[48]{};
    U slots[30]{},names[3*9]{},send[2]{},decode[7]{};
    DB entities;
    unit32::Unit actors[nUnits];
    cmdqueue32::Queue queues[nUnits],alternate[nUnits];
    cmdlist32::Immediate immediate[nUnits];
    Dispatch dispatch[nUnits];
    U builders[nUnits][0x70/4]{};
    clients::Host local{1,3,false};
    Recorder recorder;
    static void __thiscall Advance(U,U delta) { ReportAdvance(delta); }
    Original(const Input& t) {
        std::memcpy(slots,reinterpret_cast<void*>(0x1381b24),sizeof slots);
        slots[28]=P(reinterpret_cast<void*>(&Advance));Word(sim)=P(slots);
        if (t.validate) {
            Word(0x18ca52c)=sim;
            Word(sim+0x8d0)=P(map);
            armyVt[47]=0x80b870;
        }
        Word(sim+0x8dc)=P(vm.wrapper);Word(sim+0x9cc)=P(&entities);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        *reinterpret_cast<unsigned char*>(sim+0x906)=t.cheats;
        Word(sim+0x948)=P(names);Word(sim+0x94c)=P(names+27);Word(sim+0x954)=255;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        for (U i=0;i<nUnits;++i) {
            U u=actors[i].Obj();
            Word(u+0x198)=Id(i);Word(u+0x1ac)=sim;
            entities.nodes[i].value=u+8;
            U army=P(armies[i]);
            if (t.validate) {
                Word(army)=P(armyVt);
                Word(u+0x738)=t.Capabilities(i);
                Word(u+0x358)=t.Mobile(i)?5:1;
                Word(u+0x758)=t.Mobile(i);
            }
            if (t.flags[i]) Word(u+0x1b0)=army;
            Call(0x402ec0,{0,army+0x148});
            U out[3]{};
            if (t.flags[i]&1) Call(0x404650,{0,0,0,0,t.source,P(out)},{army+0x148});
            Word(army+0x1e8)=t.flags[i]==3;
            queues[i].unit=alternate[i].unit=immediate[i].unit=u;
            Word(u+0x75c)=P(queues+i);Word(u+0x760)=P(alternate+i);Word(u+0x764)=P(immediate+i);
            U b=P(builders[i]);
            Check(Call(0x6582b0,{},{b})==b);
            Word(b+4)=u;
            Call(0x658290,{0,b},{i!=3});
            if (i!=4) Word(u+0x85c)=b;
            dispatch[i].index=i;
            Word(u+0x84c)=Word(u+0x850)=Word(u+0x854)=P(dispatch+i);
        }
        Call(0x5ddf70,{0,local.m},{P("local"),0,42,t.source});
        Call(0x7f0970,{P(send),local.m});
        U out=P(&recorder);
        Call(0x7ee400,{P(decode),0,P(&out)},{sim,0,P(vm.wrapper)});
        Call(0x4a4330,{local.m+4},{0,31,P(decode)});
    }
    ~Original() {
        for (auto& b:builders) Call(0x659ad0,{},{P(b)});
        Call(0x7ee440,{},{P(decode)});
        if (U p=Word(sim+0x90c)) Call(0xbbc8a0,{},{p});
        Call(0x7eb9a0,{},{db});
    }
    void EditQueued(const Input& t) {
        Edit e(t);
        if (e.deny) Word(P(armies[0])+0x1e8)=1;
        Call(0x7f1bd0,{0,P(send)},{e.id,e.newType});
        Call(0x7f1910,{0,P(send)},{e.id,e.amount});
        Call(0x7f1af0,{0,P(send)},{e.id,P(e.target)});
        if (e.cells) {
            U begin=P(e.packed.data()),end=begin+U(e.packed.size())*4;
            U data[4]{begin,end,end,begin};
            Call(0x7f1cd0,{0,P(send)},{e.id,P(data),P(e.point)});
        }
        if (e.cancel) Call(0x7f1df0,{0,P(send)},{e.id,e.unit});
        Call(0x7f1a00,{0,P(send)},{e.id,e.decrement});
        U c=Call(0x7ebdc0,{0,0,0,0,db},{t.number});
        if (c) *reinterpret_cast<unsigned char*>(c+0x149)=0;
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{2});
        if (c) {
            Number(Word(c+0x149)&255);
            Number(Word(c+0x98));Number(Word(c+0xe0));Number(Word(c+0xe4));
            for (U i=0;i<5;++i) Number(Word(c+0x9c+i*4));
            for (U it=Word(c+0xc8);it!=Word(c+0xcc);it+=4) Number(Word(it));
            *reinterpret_cast<unsigned char*>(c+0x149)=0;
        }
        Call(0x87ce80,{0,sim},{e.id,P(e.point)});
        if (c) {
            Number(Word(c+0x149)&255);
            for (U i=0;i<5;++i) Number(Word(c+0x9c+i*4));
        }
        for (U i=0;i<nUnits;++i) {
            Number(Word(actors[i].Obj()+0x18e)&255);
            Number(queues[i].values.Size());Number(alternate[i].values.Size());
            Number(Call(0x657da0,{0,P(builders[i])}));
        }
    }
    void Run(const Input& t) {
        U ids[10]{},output[3]{};
        Call(0x402ec0,{0,P(ids+2)});
        for (U id:t.selected) Call(0x404650,{0,0,0,0,id,P(output)},{P(ids+2)});
        cmd32::Command order(t.type);
        auto* x=order.values;
        x[0]=t.number;x[4]=2;
        float point[]{4.0f,8.0f,15.0f};std::memcpy(x+6,point,12);
        Call(0x7f09a0,{0,P(send)},{t.source});
        for (U pass=0;pass<=unsigned(t.repeat);++pass) {
            if (t.mode<2) Call(0x7f1480,{0,P(send)},{P(ids),P(x),t.clear,t.mode==1});
            else Call(t.mode==2?0x7f15a0:0x7f1690,{0,P(send)},{P(ids),P(x),t.clear});
        }
        Call(0x402df0,{0,P(ids+2)});
        if (t.stop) Call(0x7f2250,{},{P(send)});
        if (t.eject) Call(0x7f22e0,{0,P(send)});
        Call(0x7f2190,{0,P(send)},{1});
        Check(!Word(db+12));
        Call(0x5df390,{0,local.m},{1});
        Number(Word(sim+0x954));Number(Word(sim+0x8fc)&255);
        Number(Word(db+12));Number(Word(sim+0x9d8));
        for (U i=0;i<nUnits;++i) {
            Number(queues[i].values.Size());
            Number(alternate[i].values.Size());
            Number(immediate[i].values.Size());
            Number(Call(0x657da0,{0,P(builders[i])}));
        }
        EditQueued(t);
        if (U c=Call(0x7ebdc0,{0,0,0,0,db},{t.number})) {
            Number(Word(c+0x40));
            for (U p=Word(c+0x100);p!=Word(c+0x104);p+=4) Number(Word(Word(p)+0x190));
            for (auto& q:queues) Call(0x7fafc0,{},{P(&q)});
            for (auto& q:alternate) Call(0x7fafc0,{},{P(&q)});
            for (auto& b:builders) Call(0x657e00,{0,P(b)});
            Call(0x7f3070,{0,c},{1});
        }
        Check(!Word(db+12));
        for (U p=Word(db+0xcc4);p!=Word(db+0xcc8);p+=4) Number(Word(p));
        for (U p=Word(sim+0x90c);p!=Word(sim+0x910);p+=4) Number(Word(p));
        U digest[4];Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (U x:digest) Number(x);
    }
};
} // namespace orderflow
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned fn:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,
                      0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(fn);
    clients::Init();
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):6144;
    orderflow::Cases<orderflow::Original>(count/3,true);
    bvser32::Word(0x18ca52c)=0;
    HookJump(0x7fd000,reinterpret_cast<void*>(orderflow::Accept));
    int result=orderflow::Cases<orderflow::Original>(count-count/3);
    Call(0x109bca0); Call(0x109bc40); Call(0x109bbb0);
    return result;
}
