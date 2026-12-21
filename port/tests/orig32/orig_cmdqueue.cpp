#include "command_queue.h"

namespace cmdqueue {
using namespace cmdqueue32;
static U Table[2];
static Listener* active;
static void __thiscall Receive(Listener* p,U status) { Show(U(p-active)); Show(status); }

struct Original {
    unit32::Unit unit;
    Command commands[slots];
    Listener entries[listeners];
    Queue original;
    Immediate immediate;
    Queue* q=&original;
    Immediate* il=&immediate;
    explicit Original(bool valid)
        : original(valid?unit.Obj():0),immediate(original.unit) {
        active=entries;
        for (auto& e:entries) e.vt=P(Table+1);
        for (U i=0;i<slots;++i) Word(P(commands+i)+0x40)=40+i;
    }
    ~Original() {
        original.Reset();
        if (q!=&original) {
            q->Reset();
            Call(0x806020,{},{P(q)});
            Call(0x7fa390,{},{P(il)});
        }
    }
    static void Init() {
        RegisterQueues();
        Call(0xb661b0);
        FindQueues();
        Table[0]=Word(0x13649d4);
        Table[1]=P(reinterpret_cast<void*>(Receive));
        bptest::Describe(0x1558458,4);
        bptest::Describe(0x1558488,8);
        bptest::Describe(0x1541ff4,12);
        bptest::Describe(0x1542034,44);
        bptest::Describe(0x154205c,20);
        Check(Call(0x6573b0)==queueType);
    }
    static void Finish() {
        for (U type:{queueType,immediateType,channel,listener}) bptest::ReleaseType(type);
        U data[30]{};
        Call(0x41f430,{},{P(data)});
        data[0]=Word(status);
        Call(Slot(status,2),{0,P(data)},{0});
        Check(data[0]==0x131f4a4);
        EndQueues();
    }
    void Push(bool now,U i) {
        U cmd=i<slots?P(commands+i):0;
        if (now) il->Push(cmd);
        else {
            U link[2]{};
            Call(0x630af0,{P(link),cmd});
            Call(0x7f5770,{P(link)},{P(&q->values)});
            Call(0x630a90,{0,P(link)});
        }
    }
    U Id(U p) const { return !p ? slots:U((p-P(commands))/sizeof(Command)); }
    void Subscribe(U index) { entries[index].link.Add(q->head); }
    void Notify(U event) { Call(0x805400,{0,0,0,0,P(q),event}); }
    void Values(U type,U last,U value) {
        q->type=type;q->lastType=last;q->value=value;
        Call(0x794d20,{P(q)});
        q->flag29=true;
    }
    void Trace() {
        Show(q->unit==unit.Obj());Show(il->unit==unit.Obj());
        Show(q->type); Show(q->lastType); Show(q->value);
        Show(Call(0x794d10,{P(q)})&255); Show(q->flag29);
        for (auto fn:{0x7fa790u,0x7fa7b0u,0x7fa7e0u}) Show(Id(Call(fn,{P(q)})));
        for (U i=0;i<q->values.Size()+2;++i) Show(Id(Call(0x7fa810,{P(q),i})));
        for (U i=0;i<=slots;++i) Show(Call(0x7fa8f0,{0,0,P(q)},{i+40}));
        std::putchar('/');
        for (U i=0;i<il->values.Size();++i) Show(Id(il->values.At(i)));
        std::putchar('/');
        for (Ring* p=q->head.next;p!=&q->head;p=p->next) {
            Check(p->next->prev==p);
            Show(U((P(p)-P(entries))/sizeof(Listener)));
        }
    }
    template<class Archive> void Prepare(Archive& a,bool read) {
        Bind(a,read,unit.Obj(),unitType);
        for (auto& cmd:commands) Bind(a,read,P(&cmd),command);
        for (auto& l:entries) Bind(a,read,P(&l),listener);
    }
    void Save(FILE* f,U mode) {
        Writer w(f);
        Prepare(w,false);
        U owner[2]{};
        for (bool now:{false,true}) {
            U ref[2]{},obj=now?P(il):P(q);
            Call(now?0x7fa3b0:0x806050,{obj,0,0,0,P(ref)});
            Check(ref[0]==obj && ref[1]==(now?immediateType:queueType));
            if (mode<2) {
                Call(0xb66e90,{0,0,0,0,0,P(&w)},{P(ref),2,P(owner)});
                Check(Call(now?0x656fc0:0x656f30,{P(owner),obj},{P(&w)})==P(&w));
            } else {
                U result[2]{0,1};
                U fn=now ? (mode==2?0x7f9d40:mode==3?0x7f9d80:0x7fa350)
                         : (mode==2?0x7fbde0:mode==3?0x7fbe20:0x805fe0);
                Call(fn,{0,0,0,0,0,P(&w)},{obj,P(result)});
                Check(result[0]==1 && result[1]==1);
                if (mode==2) w.Write(ref[1],reinterpret_cast<void*>(obj));
                else if (now) Call(0x7fa490,{},{obj,P(&w)});
                else Call(0x806870,{0,0,0,0,0,P(&w)},{obj});
                if (mode==4 && now) Call(0x7fa490,{},{obj,P(&w)});
            }
        }
        for (U i=0;i<=listeners;++i) {
            U p=i==listeners?0:P(entries+(i+mode)%listeners);
            Check(Call(0x806140,{P(owner),p},{P(&w)})==P(&w));
        }
        Call(0x806b00,{},{P(&w),P(q),P(owner)});
    }
    void Load(FILE* f,U mode) {
        Reader r(f);
        Prepare(r,true);
        U owner[2]{};
        for (bool now:{false,true}) {
            U obj=0,type=now?immediateType:queueType;
            if (mode<2) {
                U p=Call(0xb66610,{},{P(&r),P(owner)});
                obj=Word(p);
                Check(obj && Word(p+4)==type && Word(p+16)==1);
                Word(p+16)=2;
                U copy=0;
                Check(Call(now?0x656f60:0x656ed0,{P(owner),0,0,0,P(&r),P(&copy)})==P(&r));
                Check(obj==copy);
            } else {
                U made[6]{0,0,0,0,0,1};
                Call(Word(type+0x18),{},{P(&r),0,P(owner),P(made)});
                obj=made[0];
                Check(obj && made[1]==type && made[4]==1 && made[5]==1);
                if (!now) {
                    Call(0x794d20,{obj});
                    reinterpret_cast<Queue*>(obj)->flag29=true;
                }
                if (mode==2) r.Read(type,reinterpret_cast<void*>(obj));
                else if (now) Call(mode==3?0x7fa3e0:0x7fa440,{0,0,0,0,P(&r)},{obj});
                else Call(0x806780,{P(&r),0,0,0,0,obj});
                if (mode==4 && now) Call(0x7fa2f0,{0,0,0,0,P(&r)},{obj});
            }
            if (now) il=reinterpret_cast<Immediate*>(obj);
            else q=reinterpret_cast<Queue*>(obj);
        }
        for (U i=0;i<=listeners;++i) {
            U p=1;
            Check(Call(0x8060e0,{P(owner),0,0,0,P(&r),P(&p)})==P(&r));
            Check(p==(i==listeners?0:P(entries+(i+mode)%listeners)));
        }
        q->head.Clear();
        Call(0x806ad0,{0,0,0,0,P(&r)},{P(q),P(owner)});
    }
};
} // namespace cmdqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdqueue::Cases<cmdqueue::Original>(argc>1?std::atoi(argv[1]):256,"cmdqueue32.tmp");
}
