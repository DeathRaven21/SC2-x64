#include "command_build.h"
#include "../cmdarchive_fixture.h"

namespace cmdarchive {
using namespace cmdbuild32;
using bvser32::Writer;
using bvser32::Reader;
using cmdlist32::Bind;
static U normalType,immediateType;
static U Type(bool instant) { return instant?immediateType:normalType; }

static U Make(bool instant,bool direct=false) {
    U result[6]{0,0,0,0,0,1};
    if (!direct) Call(Word(Type(instant)+0x18),{},{0,0,0,P(result)});
    else if (instant) Call(0x653130,{0,0,0,0,P(result)});
    else Call(0x652660,{0,0,0,0,0,P(result)});
    Check(result[0] && result[1]==Type(instant) && result[4]==1 && result[5]==1);
    return result[0];
}
struct Original {
    unit32::Unit unit;
    U sim[0xb70/4]{0x1381b24};
    cmdqueue32::Queue q{unit.Obj()};
    cmdlist32::Immediate immediate{unit.Obj()};
    cmdlist32::Command command;
    U normal=0,il=0,root=0;
    static void Init() {
        cmdbuild32::Register();
        for (U fn:{0x4083b0,0x408860,0x408a30,0x409050,0x408bb0,0x40a1e0,
                   0x106d4d0,0x106d4f0,0x106d510,0x106d550,
                   0x106d590,0x106d5b0,0x106d5d0,0x106d610,0xb661b0}) Call(fn);
        Check(bptest::Describe(0x1541e3c,4)==0x18d64d8);
        normalType=bptest::Describe(0x1541e64,0x48);
        Check(normalType==0x18d6550 && Word(normalType+0x18)==0x652650);
        Check(bptest::Describe(0x1541e90,4)==0x18d65c8);
        immediateType=bptest::Describe(0x1541eb8,0x48);
        Check(immediateType==0x18d6640 && Word(immediateType+0x18)==0x653120);
        cmdqueue32::Ring head;
        cmdqueue32::Listener entry;
        entry.link.Add(head);
        Call(0x653690,{P(&entry)});
        Check(head.next==&head && entry.link.next==&entry.link);
        Call(0x655a50,{},{0});
        Call(0x655b90,{},{0});
    }
    static void Finish() {
        for (U type:{normalType,immediateType,0x18d64d8u,0x18d65c8u}) bptest::ReleaseType(type);
        for (U fn:{0x10a54c0,0x10a5490,0x10a5430,0x10a53d0,0x10a53a0,0x10a5370,
                   0x10a5310,0x10a52b0}) Call(fn);
        cmdbuild32::Finish();
    }
    static void CheckClean() {
        Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x409ab0));
    }
    ~Original() {
        Call(0x655b90,{},{il});
        if (root) Call(0x6d8240,{},{root}); // stage only borrows this task
        Call(0x655a50,{},{normal});
        Check(q.head.next==&q.head);
    }
    template<class Archive> void Prepare(Archive& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,P(sim),simType);
        Bind(a,reading,P(&q),cmdqueue32::queueType);
        Bind(a,reading,P(&immediate),cmdqueue32::immediateType);
        Bind(a,reading,P(&command),cmdlist32::command);
    }
    void Fill(U n) {
        normal=Make(false,n%2);il=Make(true,n%2);
        for (auto obj:{normal,il}) {
            Word(obj+0x1c)=unit.Obj();
            Word(obj+0x20)=P(sim);
            Word(obj+0x24)=U(TaskValue(n));
            Word(obj+0x28)=normal+0x2c;
            Word(obj+0x2c)=n%4;
        }
        Word(normal+0x40)=(n&1)|((n&2)<<7);
        Word(normal+0x44)=n%5?P(&q):0;
        Word(il+0x34)=n%7?P(&immediate):0;
        if (n%5) reinterpret_cast<cmdqueue32::Ring*>(normal+0x38)->Add(q.head);
        if (HasStage(n)) {
            U stage=Call(0xefe00e,{},{20});
            Word(il+0x38)=Call(0x408d00,{stage});
            Check(Word(il+0x38)==stage);
        }
        if (!HasRoot(n)) return;
        root=NewChild();
        Word(root+0x1c)=unit.Obj();
        Word(root+0x20)=P(sim);
        Word(root+0x28)=il+0x2c;
        Word(root+0x2c)=n%4;
        if (HasStage(n)) {
            U thread=Call(0x408e30,{0,0,0,0,root,Word(il+0x38)},{0});
            Word(thread+0x14)=n+91;
            if (Waiting(n)) Call(0x4087f0,{thread});
            if (Child(n)) Call(0x6d6160,{0,0,0,0,0,root});
        }
        Word(Call(0x6537b0,{il+0x3c,P(&root)}))=P(&command);
    }
    void Save(FILE* file,U n) {
        Fill(n);
        Writer w(file);
        Prepare(w,false);
        U owner[2]{};
        for (bool instant:{false,true}) {
            U ref[2]{},obj=instant?il:normal;
            Check(Call(instant?0x655bc0:0x655a80,{obj,0,0,0,P(ref)})==P(ref));
            Check(ref[0]==obj && ref[1]==Type(instant));
            if (!Mode(n)) Call(0xb66e90,{0,0,0,0,0,P(&w)},{P(ref),2,P(owner)});
            else {
                Bind(w,false,obj,ref[1]);
                if (Mode(n)==1) w.Write(ref[1],reinterpret_cast<void*>(obj));
                else Call(instant?0x656c50:0x656b10,{P(&w)},{obj});
            }
            U queue=Word(obj+(instant?0x34:0x44));
            Check(Call(instant?0x656fc0:0x656f30,{P(owner),queue},{P(&w)})==P(&w));
        }
        w.Write(cmdqueue32::queueType,&q);
    }
    void Load(FILE* file,U n) {
        Reader r(file);
        Prepare(r,true);
        U owner[2]{};
        for (bool instant:{false,true}) {
            U obj=0;
            if (!Mode(n)) {
                U p=Call(0xb66610,{},{P(&r),P(owner)});
                Check(Word(p) && Word(p+4)==Type(instant) && Word(p+16)==1);
                obj=Word(p); Word(p+16)=2;
            } else {
                obj=Make(instant,n%2);
                Bind(r,true,obj,Type(instant));
                if (Mode(n)==1) r.Read(Type(instant),reinterpret_cast<void*>(obj));
                else if (instant) Call(0x656bb0,{P(&r)},{obj});
                else Call(0x656a90,{P(&r),obj});
            }
            if (instant) il=obj;
            else normal=obj;
            U queue=0;
            Check(Call(instant?0x656dc0:0x656d40,{P(owner),P(&r),0,0,0,P(&queue)})==P(&r));
            Check(queue==Word(obj+(instant?0x34:0x44)));
            Check(Word(obj+0x1c)==unit.Obj() && Word(obj+0x20)==P(sim));
            Check(int(Word(obj+0x24))==TaskValue(n) && Word(obj+0x28)==normal+0x2c);
            Check(Word(obj+0x2c)==n%4);
        }
        Check((Word(normal+0x40)&65535)==((n&1)|((n&2)<<7)));
        Check(Word(normal+0x44)==(n%5?P(&q):0) && Word(il+0x34)==(n%7?P(&immediate):0));
        Check(q.head.next==&q.head);
        r.Read(cmdqueue32::queueType,&q);
        Check(P(q.head.next)==(n%5?normal+0x38:P(&q.head)));
        U stage=Word(il+0x38);
        Check(bool(stage)==HasStage(n) && Word(il+0x44)==U(HasRoot(n)));
        if (!HasRoot(n)) return;
        U entry=Word(Word(il+0x40));
        root=Word(entry+12);
        Check(Word(root)==0x136986c && Word(entry+16)==P(&command));
        Check(Word(root+0x28)==il+0x2c);
        U thread=Word(root+12);
        Check(bool(thread)==bool(stage));
        if (stage) {
            Check(Word(thread+12)==stage && Word(thread+20)==n+91);
            Check(Word(stage+(Waiting(n)?12:4))==thread);
            U top=Word(thread+16);
            Check((top!=root)==Child(n));
            if (Child(n)) Check(Word(top+0x28)==root+0x2c && Word(top+16)==root);
        }
    }
};
} // namespace cmdarchive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdarchive::Cases<cmdarchive::Original>(argc>1?std::atoi(argv[1]):256,"cmdarchive32.tmp");
}
