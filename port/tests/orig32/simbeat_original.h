#pragma once
#include "unit_runtime.h"
#include "engine_stats.h"
#include "taskcounts.h"
#include "spatial_entities.h"
#include "../simbeat_fixture.h"

namespace simbeat {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline void Pair(U p) { Word(p)=Word(p+4)=p; }
inline void Append(U head,U p) {
    Word(p)=Word(head);Word(p+4)=head;
    Word(Word(head)+4)=p; Word(head)=p;
}
struct DB {
    struct Node {
        Node *left,*parent,*right;
        U id=0,entity=0;
        unsigned char color=1,nil=0;
    };
    U unused=0;
    Node* head=&sentinel;
    U count=maximum;
    Node sentinel{},nodes[maximum]{};
    DB() {
        sentinel.nil=1;
        sentinel.parent=sentinel.left=nodes;
        sentinel.right=nodes+maximum-1;
        for (U i=0;i<maximum;++i) {
            auto& x=nodes[i];
            x.left=&sentinel;x.right=i+1<maximum?&x+1:&sentinel;x.parent=i?&x-1:&sentinel;
        }
    }
};

static void __thiscall Bind(U,U) { Show(0x500); }
static void __cdecl StartArmies() { Show(0x501); }
static void __stdcall StartQueue40(U) { Show(0x502); }
static void __cdecl StartQueue74() { Show(0x503); }
static void __cdecl StartQueue94() { Show(0x504); }
static void __thiscall RunArmy(U p) { Show(0x600+Word(p+4)); }
static void __stdcall UpdateGroups(U seconds) { Show(0x700);Show(seconds); }
static void __stdcall Paths(U,U tick) { Show(0x701);Show(tick); }
static U __thiscall GetDB(U p) { return Word(p+8); }
static void __thiscall FullRecon(U p,U count) { Show(0x800+Word(p+4));Show(count); }
static void __thiscall PartialRecon(U p) { FullRecon(p,0); }
static void __thiscall AfterRecon(U) { Show(0x805); }
extern "C" void __cdecl CaptureCleanup(U u) { Show(0x806);Show(Word(u+0x198));Byte(u+0x9b1)=0; }
static __attribute__((naked)) void FromEax() {
    asm volatile("push %eax\n\tcall _CaptureCleanup\n\tadd $4,%esp\n\tret");
}
static void __thiscall Destroy(U p) { Show(0x807);Show(Word(p+0x190)); }
static void __thiscall AfterEntities(U) { Show(0x900); }
static void __stdcall Decals(U) { Show(0x901); }
static void __stdcall Checksum(U) { Show(0x902); }
static void __thiscall Observe(U self,U sim) { Show(0x910+Word(self+12));Show(Byte(sim+0x91c)); }
static int __thiscall Execute(U p) { Show(Word(p+24));return 1; }
static U __thiscall Period(U p) { return p+4; }
static void Redirect(bool liveNavigation=false,bool liveSkirmish=false) {
    taskcounts32::Prepare();spatial32::Prepare();
    if (!liveSkirmish) {
        HookJump(0x93e4d0,reinterpret_cast<void*>(StartArmies));
        HookJump(0x93e710,reinterpret_cast<void*>(StartQueue40));
        HookJump(0x93e860,reinterpret_cast<void*>(StartQueue74));
        HookJump(0x93eba0,reinterpret_cast<void*>(StartQueue94));
    }
    if (!liveNavigation) {
        HookJump(0xb42330,reinterpret_cast<void*>(UpdateGroups));
        HookJump(0xb4d9c0,reinterpret_cast<void*>(Paths));
    }
    HookJump(0x79b240,reinterpret_cast<void*>(FromEax));
    HookJump(0x8b1180,reinterpret_cast<void*>(Decals));
    HookJump(0x87de60,reinterpret_cast<void*>(Checksum));
    Word(0x18e4d94)=0;
}
struct Original {
    U raw[0xb00/4]{},sim=P(raw),dirty=sim+0xae8;
    U vt[60]{},route[3]{1,2,3};
    U control[18]{},controller=P(control),rules[5]{},rule=P(rules);
    U armyVT[19]{},army[4][3]{},armyList[4]{};
    U recon[4][2]{},reconVT[3]{};
    U listenVT[4]{},listen[3][4]{};
    U varVT[3]{},var[2]{},values[1]{P(var)};
    U previous[3]{0,2,1},next[3]{0,2,1};
    U proxy=sim+0xac8;
    U tasks[4][7]{},taskVT[2]{};
    struct Delivery {
        U* vt;
        U methods[18]{},decode[7]{},send[2]{};
        Delivery() : vt(methods) { methods[17]=P(reinterpret_cast<void*>(Broadcast)); }
        static void __thiscall Broadcast(Delivery* self,U* message) {
            Check(message[1]-message[0]==7 && Byte(*message)==0);
            Call(0x7ee4f0,{0,P(self->decode)},{P(message)});
        }
    } clients;
    DB db;
    unit32::Unit u[units];
    unit32::Entity others[maximum-units];
    Original(const Trial& v) {
        Word(sim)=0x1381b24;
        U record=0;
        Call(0x7f0970,{P(clients.send),P(&clients)});
        Call(0x7ee400,{P(clients.decode),0,P(&record)},{sim,0,0});
        Word(sim+0x8cc)=P(&rule);rules[4]=P(reinterpret_cast<void*>(Bind));
        Word(sim+0x8c8)=P(&controller);
        control[14]=P(reinterpret_cast<void*>(AfterRecon));control[16]=P(reinterpret_cast<void*>(AfterEntities));
        Word(sim+0x92c)=Word(sim+0x930)=P(route);
        Word(sim+0x9cc)=P(&db);
        Word(sim+0x8f8)=v.AI()?P(route):0;
        Word(sim+0x918)=v.beat;Word(sim+0x920)=v.tick;
        Byte(sim+0x8fd)=v.Stopped();Word(sim+0x900)=v.Paused()?2:~0u;
        Byte(sim+0x904)=v.Single();Word(sim+0x9a8)=v.state;
        Word(sim+0x9c4)=Word(sim+0x9c8)=P(previous);
        Word(sim+0x9bc)=Word(sim+0x9c0)=P(next);
        varVT[2]=P(reinterpret_cast<void*>(Period));
        var[0]=P(varVT);var[1]=v.period;
        Word(sim+0x9fc)=P(values);Word(sim+0xa00)=P(values+1);
        taskVT[1]=P(reinterpret_cast<void*>(Execute));
        for (U j=0;j<4;++j) {
            U stage=sim+stages[j],task=P(tasks[j]);
            Call(0x408d00,{stage});
            Call(0x4080f0,{0,0,0,0,task,0});
            Word(task)=P(taskVT);Word(task+24)=stages[j];
            Call(0x408e30,{0,0,0,0,task,stage},{0});
        }
        Pair(sim+0x9f0);
        listenVT[3]=P(reinterpret_cast<void*>(Observe));
        for (U j=0;j<v.listen;++j) {
            listen[j][0]=P(listenVT);listen[j][3]=j;
            Append(sim+0x9f0,P(listen[j])+4);
        }
        armyVT[8]=P(reinterpret_cast<void*>(GetDB));
        armyVT[18]=P(reinterpret_cast<void*>(RunArmy));
        reconVT[1]=P(reinterpret_cast<void*>(FullRecon));reconVT[2]=P(reinterpret_cast<void*>(PartialRecon));
        for (U j=0;j<v.armies;++j) {
            armyList[j]=P(army[j]);
            army[j][0]=P(armyVT);army[j][1]=j;army[j][2]=P(recon[j]);
            recon[j][0]=P(reconVT);recon[j][1]=j;
        }
        Word(sim+0x938)=P(armyList);Word(sim+0x93c)=P(armyList+v.armies);
        Pair(dirty);
        vt[38]=P(reinterpret_cast<void*>(Destroy));
        for (U j=0;j<maximum;++j) {
            auto e=db.nodes[j].entity=j<units?u[j].Entity():others[j-units].Obj();
            Word(e)=P(vt);Word(e+0x1a4)=sim;
            Word(e+0x190)=db.nodes[j].id=v.ids[j];
            Word(e+0x1ac)=Word(e+0x98)=Word(e+0xd0)=floats::Bits(1.f);
            Word(e+0x1bc)=floats::Bits(float(j+1));Word(e+0x1cc)=floats::Bits(float(2*j+1));
            if (j>=units) continue;
            auto p=u[j].Obj();
            Byte(p+0x9b1)=(v.retire>>j)&1;
            Byte(p+0x18d)=(v.dead>>j)&1;
            for (U k=0;k<9;++k) Word(p+0x3a8+k*4)=floats::Bits(float(j*10+k+1));
        }
        for (U j=0;j<v.changed;++j) Append(dirty,db.nodes[v.order[j]].entity+0x60);
        Call(0x880380,{0,0,0,0,proxy});
        Check(Word(Word(proxy))==proxy && !Word(proxy+0x1c));
        if (v.destroyed) {
            U blocks=Call(0xefe00e,{},{20*4});
            for (U j=0;j<20;++j) Word(blocks+j*4)=0;
            Word(proxy+0x10)=blocks;Word(proxy+0x14)=20;
            Word(proxy+0x18)=v.offset;Word(proxy+0x1c)=v.destroyed;
            for (U j=0;j<v.destroyed;++j) {
                U offset=(v.offset+j)%80;
                U& page=Word(blocks+(offset/4)*4);
                if (!page) page=Call(0xefe00e,{},{16});
                U item=page+4*(offset%4);
                Word(item)=db.nodes[v.order[j]].entity;
                U cursor[]{Word(proxy),v.offset+j};
                Check(Call(0x8842b0,{0,0,P(cursor)})==item);
            }
            Check(Word(Call(0x880410,{proxy}))==db.nodes[v.order[0]].entity);
        }
    }
    ~Original() {
        Call(0x8803c0,{proxy});
        Check(!Word(proxy+0x10) && !Word(proxy+0x14) && !Word(proxy+0x18) && !Word(proxy+0x1c));
        Call(0x7ee440,{},{P(clients.decode)});
        for (U j=0;j<4;++j) {
            Call(0x408150,{0,P(tasks[j])});
            Call(0x408d40,{},{sim+stages[j]});
        }
    }
    void Advance(U delta) { Call(0x7f2190,{0,P(clients.send)},{delta}); }
    void TraceHeap() {
        U first=Word(proxy+0x18),last=first+Word(proxy+0x1c);
        // A zero partition budget takes the heap path for ranges above 32.
        Call(0x8891b0,{},{0,0,Word(proxy),first,Word(proxy),last});
        for (U i=first;i<last;++i) {
            U cursor[]{Word(proxy),i};
            Show(Word(Word(Call(0x8842b0,{0,0,P(cursor)}))+0x190));
        }
    }
    void Trace() {
        std::putchar('/');
        RecordFlags(Word(sim+0x920),Word(sim+0x9a8),Byte(sim+0x91c),Byte(sim+0x905),Byte(sim+0x904));
        Show(previous[1]);Show(next[1]);Show(Word(sim+0xae4));
        for (auto& x:u) {
            Show(Byte(x.Obj()+0x9b1));
            for (U k=0;k<9;++k) Show(U(floats::FromBits(Word(x.Obj()+0x3a8+4*k))));
        }
        U seen=0;
        for (U p=Word(dirty+4);p!=dirty;p=Word(p+4)) {
            Check(++seen<=maximum && Word(Word(p+4))==p);
            U e=p-0x60;
            Show(Word(e+0x190));
            for (U o:{0xa8,0xc4,0xd0}) Show(U(floats::FromBits(Word(e+o))));
        }
        auto* stat=stats32::Lookup(stats32::Get(),"Tick",false);
        Show(stat ? U(stat->mValue):0);
    }
};
} // namespace simbeat
