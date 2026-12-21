#include "unit_types.h"
#include "command_queue.h"
#include "../cmdops_fixture.h"
#include <cstdarg>
#include <new>

namespace cmdops {
using namespace cmdqueue32;

static int __cdecl PrintLog(FILE* file,const char* fmt,va_list args) {
    return std::vfprintf(file,fmt,args);
}
struct Wake {
    U* table;
    U index;
    static void __thiscall Report(Wake* w) { Show(0x70+w->index); }
    explicit Wake(U i) : index(i) {
        static U functions[]{0,P(reinterpret_cast<void*>(Report))};
        table=functions;
    }
};
struct Watch : Listener {
    Queue* queue=nullptr;
    U index=0;
    static void __thiscall Report(Watch* self,U status) {
        auto& q=*self->queue;
        U first=q.values.Size()?Word(q.values.At(0)+0x40):0;
        State(self->index,status,q.values.Size(),first,q.dirty,
              *reinterpret_cast<unsigned char*>(q.unit+0x18e)!=0);
    }
    void Connect(Queue* q,U i) {
        static U callback=P(reinterpret_cast<void*>(Report));
        queue=q;index=i;vt=P(&callback);link.Add(q->head);
    }
};
static U unit,product,work;
static void __cdecl StartProduct(U task,U bp,U cmd,U source) {
    Check(Word(task+0x1c)==unit && bp==product && cmd==work && !source);
    Show(0x609);
}
static void __cdecl StartUpgrade(U task,U bp) {
    Check(Word(task+0x1c)==unit && bp==product);
    Show(0x61d);
}
struct Original {
    unit32::Unit owner;
    U u=owner.Obj();
    cmdlist32::Command cmds[size];
    struct Rules {
        U* vt=methods;
        U methods[51]{},modules[10]{};
        static U __thiscall LookupModule(Rules* self,const char* name) {
            Check(!std::strcmp(name,"UPGRADEMODULE"));return P(self->modules);
        }
        Rules() {
            methods[50]=P(reinterpret_cast<void*>(LookupModule));
            modules[4]=P(modules+8);modules[5]=P(modules+9);
        }
    } rules;
    U sim[0x8d0/4]{};
    U target[0x900/4]{0x135aef0};
    reftest::Text labels[2];
    Wake wake[2]{Wake(0),Wake(1)};
    Watch watches[2];
    alignas(Queue) unsigned char storage[2][sizeof(Queue)];
    Queue* queues[2];
    Queue* q;
    static void Init() {
        unit32::Register();
        HookJump(0x6c5940,reinterpret_cast<void*>(StartProduct));
        HookJump(0x6c35e0,reinterpret_cast<void*>(StartUpgrade));
        Call(0x1069950);Call(0x1069ef0);
        Check(Lookup(0x1539c60));
        Call(0xb661b0);
        HookJump(0xf04455,reinterpret_cast<void*>(PrintLog));
    }
    explicit Original(U round,FILE* log) {
        Word(u+0x198)=0x80003000+round;
        Word(u+0x1ac)=P(sim);
        Word(u+0x31c)=(round&1)<<14;
        sim[0x24/4]=P(log);
        Call(0xb7f3f0,{P(sim)+0x58});
        labels[0].assign("CONSTRUCTION",12);
        labels[1].assign(Category(round),std::strlen(Category(round)));
        target[0x64/4]=P(labels);
        target[0x68/4]=P(labels+2);
        for (U i=0;i<size;++i) {
            auto p=P(cmds+i);
            Word(p+0x40)=0x88000000+i;
            Word(p+0x5c)=P(target);
            Word(p+0x98)=Type(round,i);
            Word(p+0xe4)=1+i;
            Word(p+0xe8)=Word(p+0xec)=0xc0000000;
            Word(p+0x144)=Sequence(round,i);
            Word(p+0x148)=0x1000000;
            Word(p+0xf8)=Word(p+0xfc)=p+0xf8;
            Word(p+0x100)=Word(p+0x104)=Word(p+0x10c)=p+0x110;
            Word(p+0x108)=p+0x120;
        }
        for (U i=0;i<2;++i) {
            auto* queue=queues[i]=::new (storage[i]) Queue(u);
            queue->type=12;queue->lastType=16;
            Word(u+0x75c+i*4)=P(queue);
            Word(u+0x84c+i*4)=P(wake+i);
            watches[i].Connect(queue,i);
        }
        Select(0);
    }
    void GuardOrders(U i) {
        unit=u;product=P(target);work=P(cmds+1);
        sim[0x8cc/4]=P(&rules);rules.modules[8]=i%4==1;
        Word(work+0x3c)=P(sim);
        Word(u+0x19c)=product;
        *reinterpret_cast<unsigned char*>(u+0x368)=i&1;
        U raw[0x9c/4]{};
        U task=P(raw);
        Word(task+0x1c)=u;Word(task+0x20)=P(sim);Word(task+0x70)=0x100;
        Word(work+0x98)=i%5==0?29:9;
        Word(work+0xe0)=5;Word(work+0xe4)=1+(i/2)%3;
        Append(1);Append(4);
        Word(task+0x24)=3;
        Show(Call(0x6e42c0,{0,task}));Show(Word(task+0x40)==work+4);Show(Word(task+0x78)==u+4);
        Word(task+0x24)=5;
        Word(task+0x2c)=i%7==0?2:1;
        Show(Call(0x6e42c0,{0,task}));Show(Word(task+0x40)==0);
        Show(Word(work+0xe4));Show((Word(work+0x148)>>8)&255);Show(q->values.Size());Show(q->values.At(0)==work);
        Call(0x630860,{task+0x78});Clear();
        Word(u+0x31c)&=~1u;
        Word(work+0x98)=18;Word(work+0xe0)=~0u;Word(work+0xe4)=2;
        Word(work+0x148)&=~0xff00u;
    }
    void Select(U index) { q=queues[index]; }
    void Reset() { q->dirty=false;*reinterpret_cast<unsigned char*>(u+0x18e)=0; }
    void Append(U i) { Call(0x7fa930,{P(q)},{P(cmds+i)}); }
    void Insert(U i,int at) { Call(0x7fa830,{P(cmds+i)},{P(q),U(at)}); }
    U RemoveAt(U i) { return Call(0x7faa90,{},{P(q),i})&255; }
    U Remove(U i) { return Call(0x7fab20,{},{P(q),P(cmds+i)})&255; }
    void Pop() { Call(0x7faa20,{},{P(q)}); }
    void RotateFront() { Call(0x7fabc0,{},{P(q)}); }
    U RotateAt(U index) { return Call(0x7fada0,{0,index},{P(q)})&255; }
    U Rotate(U i) { return Call(0x7faf00,{0,0,0,0,0,P(q)},{P(cmds+i)})&255; }
    void SetRemaining(U i,int n) { Call(0x7fb270,{0,i,U(n),0,P(q)}); }
    void Clear() { Call(0x7fafc0,{},{P(q)}); }
    void TraceCommands() {
        for (auto& c:cmds) {
            U p=P(&c);
            bool attached=Word(p+0x104)!=Word(p+0x100);
            if (attached) Check(Word(Word(p+0x100))==u+8);
            cmdops::Command(attached,*reinterpret_cast<bool*>(p+0x149),
                *reinterpret_cast<bool*>(p+0x14b),*reinterpret_cast<float*>(p+0xe8),
                *reinterpret_cast<float*>(p+0xec));
        }
    }
    void Trace() {
        U total=37;
        Show(Call(0x7fb2d0,{0,P(q),0,0,0,P(&total)})); Show(total);
        Show(q->type);Show(q->lastType);Show(q->dirty);Show(Call(0x7faf50,{P(q)})&255);
        for (U i=0;i<q->values.Size()+1;++i) {
            if (i<q->values.Size()) Show(Word(q->values.At(i)+0x40));
            Show(Call(0x7fb240,{P(q),i}));
        }
        TraceCommands();
    }
    void Close() {
        for (auto* it:queues) it->~Queue();
        TraceCommands();
        for (auto& c:cmds) Check(!c.head && Word(P(&c)+0x100)==P(&c)+0x110);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        for (U word:digest) Show(word);
    }
};
} // namespace cmdops

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdops::Cases<cmdops::Original>(argc>1?std::atoi(argv[1]):256,"cmdops32.tmp");
}