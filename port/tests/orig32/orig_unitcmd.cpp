#include "blueprint_types.h"
#include "taskcounts.h"
#include "../unitcmd_fixture.h"

namespace unitcmd {
using namespace bvser32;
static U command,eventType,channel,listener,weak;

static void Setup() {
    Redirect();
    taskcounts32::Prepare();
    for (U fn:{0xb5edb0,0x1066240,0x107cb20,0x107cb40,0x107cb80,0x107cc50,
               0x10709f0,0x107cc70,0xb661b0}) Call(fn);
    eventType=bptest::Describe(0x154745c,4);
    channel=bptest::Describe(0x15576c8,8);
    listener=bptest::Describe(0x1547480,12);
    command=bptest::Describe(0x1541ee4,0x180);
    weak=bptest::Describe(0x153fe64,8);
    Check(Word(Word(command+0x2c)+0x1c)==0x34);
    Check(Call(0x6be830)==listener && Call(0x7f2b80)==command && Call(0x7f7f10)==channel);
    Check(Call(0x7f5c30,{0,weak})==weak+0x64 && Call(0x7f5c40,{0,weak})==weak+0x64);
}

struct Ring {
    Ring *prev=this,*next=this;
    void Remove() { Call(0x626510,{P(this)}); }
    void Add(Ring& node) {
        node.Remove();
        node.prev=prev; node.next=this;
        prev->next=&node; prev=&node;
    }
};
struct Entry { U vt=0; Ring link; };
struct Weak { U owner=0,next=0; };
struct Vector {
    U ignored;
    Weak *begin,*end,*cap;
    U Size() const { return (P(end)-P(begin))/8; }
    void Reset() {
        if (begin) {
            Call(0x65dfb0,{0,P(begin),P(end)},{0});
            Call(0xbbc8a0,{},{P(begin)});
        }
        begin=end=cap=nullptr;
    }
};
struct alignas(8) Storage {
    U words[96]{};
    U Obj() const { return P(this); }
    unsigned char& Flag(U n) { return *reinterpret_cast<unsigned char*>(Obj()+n); }
    Ring& Head() { return *reinterpret_cast<Ring*>(Obj()+0x34); }
    Vector& Links() { return *reinterpret_cast<Vector*>(Obj()+0x150); }
};
static_assert(sizeof(Storage)==0x180 && sizeof(Vector)==16);
struct Original;
static Original* state;
static U table[2];
static void __thiscall Receive(Entry*,int);

struct Original {
    Storage slots[4];
    U objects[4]{};
    Entry listeners[6];
    U action=0;
    Original() {
        state=this;
        for (auto& l:listeners) l.vt=P(table+1);
        for (U i=0;i<4;++i) {
            auto p=objects[i]=slots[i].Obj();
            Check(Call(0x7f2f00,{},{p})==p);
            bptest::CheckObject(p,command);
            Check(taskcounts32::Count(0x7f6240)==int(i+1));
        }
    }
    ~Original() {
        for (auto& l:listeners) l.link.Remove();
        for (U i=0;i<4;++i) if (objects[i]) Destroy(i);
        Check(!taskcounts32::Count(0x7f6240));
    }
    static void Init() {
        Setup();
        // The two handlers guard the replacement buffer and an in-place tail.
        Check(Word(0x1482ea8)==0x7f64b1 && Word(0x1482eb8)==0x7f657b);
        Ring head,a,b;
        head.Add(a);head.Add(b);
        Call(0x7f30a0,{P(&a)});
        Check(head.next==&b && b.prev==&head && a.prev==&a && a.next==&a);
        Call(0x7f30c0,{P(&b)});
        Check(head.next==&head && head.prev==&head && b.next==&b && b.prev==&b);
        table[0]=Word(0x1368da0);
        table[1]=P(reinterpret_cast<void*>(&Receive));
    }
    static void Finish() {
        for (U type:{command,channel,listener,weak}) bptest::ReleaseType(type);
        U data[30]{};
        Call(0x41f430,{},{P(data)});
        data[0]=Word(eventType);
        Call(Slot(eventType,2),{0,P(data)},{0});
        Check(data[0]==0x131f4a4);
    }
    void Destroy(U id) {
        // A blank command has no simulation. Release the vector, instance
        // counter and script base directly, bypassing the live Sim callbacks.
        slots[id].Links().Reset();
        Call(0x7f5750);
        Call(0x4fb400,{},{objects[id]});
        objects[id]=0;
    }
    void Defaults() {
        auto p=objects[0];
        auto& s=slots[0];
        Check(!Word(p+4) && !Word(p+0x3c) && !Word(p+0x5c) && !Word(p+0x74));
        Check(Word(p+0x34)==p+0x34 && Word(p+0x38)==p+0x34);
        Check(Word(p+0xf8)==p+0xf8 && Word(p+0xfc)==p+0xf8);
        for (U offset:{0x80,0xc8,0x100}) {
            U v=p+offset;
            Check(Word(v)==v+16 && Word(v+4)==v+16 && Word(v+12)==v+16);
            Show((Word(v+8)-Word(v))/4);
        }
        Raw(reinterpret_cast<void*>(p+0x40),28);
        Raw(reinterpret_cast<void*>(p+0x98),44);
        Raw(reinterpret_cast<void*>(p+0xe0),20);
        Show(s.Flag(0x120)); Show(s.Flag(0x121));
        Raw(reinterpret_cast<void*>(p+0x124),28);
        Show(s.Flag(0x140)); Show(Word(p+0x144));
        for (U j=0x148;j<=0x14c;++j) Show(s.Flag(j));
        for (U j=0x154;j<=0x174;j+=4) Check(!Word(p+j));
    }
    void Flags(U a,U b,U type,U target) {
        auto p=objects[0];
        for (U i=0;i<4;++i) {
            slots[i].Flag(0x14b)=(a>>i)&1;
            slots[i].Flag(0x14c)=(b>>i)&1;
            Show(Call(0x7f2be0,{objects[i]})&255);
            Show(Call(0x7f2bf0,{objects[i]})&255);
        }
        Word(p+0x98)=type;
        Word(p+0x124)=target;
        for (U j:{0,1}) Show(Call(0x7f41d0,{0,p},{j})&255);
        for (U j:{0,1}) {
            slots[0].Flag(0x149)=0;
            Call(0x7f2c20+16*j,{p,0,0,0,0,0,j?b:a});
            Raw(reinterpret_cast<void*>(p+0xe8),8);
            Show(slots[0].Flag(0x149));
        }
    }
    void Insert(U kind,U id,U n,U index) {
        auto& v=slots[0].Links();
        Weak link;
        Call(0x630a40,{P(&link),id?objects[id]:0});
        Weak check;
        Call(0x630ab0,{P(&check),0,P(&link)});
        Check(check.owner==link.owner);
        Call(0x630a90,{0,P(&check)});
        U pos=index%(v.Size()+1);
        auto slot=P(v.begin)+pos*8;
        U source=kind==3 && v.Size() ? P(v.begin)+(index%v.Size())*8 : P(&link);
        if (kind==0) Call(0x7f5770,{source},{P(&v)});
        else if (kind==1) {
            U out=0;
            Check(Call(0x7f57e0,{0,0,source,0,0,P(&v)},{P(&out),slot})==P(&out));
            Check(out==P(v.begin)+pos*8);
        } else Call(0x7f6340,{},{P(&v),slot,n,source});
        Call(0x630a90,{0,P(&link)});
    }
    void Trace() {
        auto& v=slots[0].Links();
        Show(v.Size()); Show((P(v.cap)-P(v.begin))/8);
        Show(Call(0x7f47a0,{objects[0]})&255);
        Vector copy{};
        Check(Call(0x7f2c00,{objects[0],0,0,0,P(&copy)})==P(&copy));
        Check(copy.Size()==v.Size());
        for (U i=0;i<v.Size();++i) {
            U p=P(v.begin+i);
            U target=Call(0x630b40,{p});
            Check(target==Call(0x630b50,{P(copy.begin+i)}));
            U ref[2]{};
            Call(0x7f5c80,{0,weak+0x64},{P(ref),p,U(-3)});
            Check(ref[0]==target && ref[1]==command);
            Check(Call(0x7f5c50,{0,weak+0x64},{p})==bool(target));
            if (i<2) {
                U w[]{p,weak};
                reftest::Text text{};
                Call(0x7f5ab0,{0,weak},{P(&text),P(w)});
                Lexical(std::string(reftest::Data(text),text.size),reinterpret_cast<void*>(target));
                Call(0x4034a0,{0,P(&text)});
            }
            Show(!target?0:target==objects[1]?1:target==objects[2]?2:3);
        }
        copy.Reset();
        for (U i=1;i<=3;++i) {
            std::putchar('/');
            for (U p=objects[i]?Word(objects[i]+4):0;p;p=Word(p+4)) {
                U j=(p-P(v.begin))/8;
                Check(j<v.Size());
                Show(j);
            }
        }
    }
    void Attach(U i) { slots[0].Head().Add(listeners[i].link); }
    void Notify(U a) {
        action=a;
        std::putchar('[');
        Call(0x7f4820,{objects[0]});
        std::putchar(']');
        for (auto* p=slots[0].Head().next;p!=&slots[0].Head();p=p->next) {
            Check(p->next->prev==p);
            Show((P(p)-P(listeners))/sizeof(Entry));
        }
    }
    template<class A> void Register(A& a,bool read) {
        auto add=[&](U p,U type) {
            U ref[]{p,type};
            if (read) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        };
        for (auto p:objects) add(p,command);
        for (auto& l:listeners) add(P(&l),listener);
    }
    void Save(FILE* f,U event) {
        Writer w(f);
        Register(w,false);
        w.Write(eventType,&event);
        w.Write(channel,&slots[0].Head());
        for (U p:{P(listeners),P(listeners+5),0u})
            Check(Call(0x7f7b00,{0,p},{P(&w)})==P(&w));
        auto& v=slots[0].Links();
        for (auto p=v.begin;p!=v.end;++p) w.Write(weak,p);
    }
    void Load(FILE* f) {
        for (auto& l:listeners) slots[1].Head().Add(l.link);
        Reader r(f);
        Register(r,true);
        U event=0;
        r.Read(eventType,&event);
        Show(event);
        r.Read(channel,&slots[0].Head());
        for (U p:{P(listeners),P(listeners+5),0u}) {
            U value=~0u;
            Check(Call(0x7f7aa0,{0,0,0,0,P(&r),P(&value)})==P(&r));
            Check(value==p);
        }
        auto& v=slots[0].Links();
        for (auto p=v.begin;p!=v.end;++p) {
            Call(0x630af0,{P(p),objects[1]});
            r.Read(weak,p);
        }
        auto& other=slots[1].Head();
        while (other.next!=&other) other.next->Remove();
    }
};
static void __thiscall Receive(Entry* e,int value) {
    Check(value==0);
    U i=U(e-state->listeners);
    Show(i);
    switch ((state->action>>(i*2))&3) {
    case 1: e->link.Remove(); break;
    case 2: state->listeners[(i+1)%6].link.Remove(); break;
    case 3: state->Attach((i+2)%6); break;
    }
}
} // namespace unitcmd
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return unitcmd::Cases<unitcmd::Original>(argc>1?std::atoi(argv[1]):256,"unitcmd32.tmp");
}
