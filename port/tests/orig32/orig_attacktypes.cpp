#include "attacker_types.h"
#include "../formation_fixture.h"

namespace formation {
using bvser32::Lookup;
using bvser32::Word;
static U event,channel,listener,base,concrete;
struct Entry {
    U vt=0x1368d9c,prev=P(&prev),next=P(&prev);
    void Remove() { Call(0x626510,{P(&prev)}); }
    void Add(U head) {
        Remove();prev=Word(head);next=head;
        Word(prev+4)=Word(head)=P(&prev);
    }
    ~Entry() { Remove(); }
};

struct Original {
    attacker32::Attacker owners[3];
    Entry entries[count];
    U seq=0;
    Original() {
        U obj=owners[0].Obj(),ref[2]{};
        Call(0x692f50,{0,obj+12},{P(ref)});
        Check(ref[0]==obj && ref[1]==concrete);
        Call(0x7adb50,{},{P(ref),obj});
        Check(ref[0]==obj && ref[1]==concrete);
        Check(Call(0x692f30)==concrete && Call(0x692f10)==concrete);
    }
    static void Init() {
        scripttask32::Setup();
        for (U f:{0x699640,0x692cc0,0x699640,0x692cf0,0x692e80,0x692eb0,0x692e80,0x692ee0}) Call(f);
        attacker32::RegisterTypes();
        Call(0xb661b0);
        event=bptest::Describe(0x1545dfc,4);
        channel=bptest::Describe(0x1545efc,8);
        listener=bptest::Describe(0x1545f38,12);
        base=bptest::Describe(0x1545e24,12);
        concrete=bptest::Describe(0x1545e44,0xb0);
        std::printf("%s",reinterpret_cast<char*>(Word(event+0x64)));
        for (U p=Word(event+0x6c);p!=Word(event+0x70);p+=8)
            Name(reinterpret_cast<char*>(Word(p+4)),int(Word(p)));
        std::puts("");
        Check(Word(Word(base+0x2c)+8)==4);
        U start=Word(concrete+0x2c);
        Check(Word(start+8)==0 && Word(start+28)==12);
        Check(Word(base+20)==0x692e70 && Word(base+28)==0x692e60);
    }
    static void Finish() {
        for (U t:{channel,listener,base,concrete}) bptest::ReleaseType(t);
        U data[30]{};
        Call(0x41f430,{},{P(data)});data[0]=Word(event);
        Call(0x692b40,{0,P(data)},{0});Check(data[0]==0x131f4a4);
        Call(0x41f430,{},{P(data)});
        Call(0x692b60,{0,0,0,0,P(data)});
        for (U i=0;i<2;++i) {
            Call(0xb5cb00,{0,P(data)});
            if (i) Call(0x693150,{0,0,0,0,P(data)});
            else Call(0x692e50,{P(data)});
            Check(data[12]-data[11]==20*(i+1));
            Call(i?0x693110:0x692e10,{0,0,0,0,P(data)});
            Check(!data[11] && data[0]==0x131f4a4);
        }
        Call(0x10a7360);Call(0x10a7390);
        attacker32::ReleaseTypes();
        scripttask32::Finish();
    }
    void Add(U queue,U slot) { entries[slot].Add(owners[queue].Obj()+4);seq=seq*13+slot+1; }
    void Remove(U slot) { entries[slot].Remove(); }
    void Trace() {
        for (auto& q:owners) {
            std::putchar('[');
            U n=0,head=q.Obj()+4;
            for (U p=Word(head+4);p!=head;p=Word(p+4)) {
                Check(++n<=count && Word(Word(p+4))==p);
                U j=0;
                while (j<count && P(&entries[j].prev)!=p) ++j;
                Check(j<count);Show(j);
            }
            std::putchar(']');
        }
    }
    template<class A> void Bind(A& a,bool read) {
        for (auto& entry:entries) cmdlist32::Bind(a,read,P(&entry),listener);
        cmdlist32::Bind(a,read,owners[0].Obj(),concrete);
    }
    U value=0;
    void Save(FILE* f,U mode) {
        bvser32::Writer a(f);
        Bind(a,false);
        U obj=owners[0].Obj(),owner[2]{};
        value=seq;
        a.Write(event,&value);
        if (mode==0) a.Write(base,&owners[0]);
        if (mode==1) Call(0x692e70,{},{P(&a),obj,0,0});
        if (mode==2) Call(0x69a550,{},{P(&a),obj+4,1,0});
        for (U p:{obj,0u}) Check(Call(0x7eb5b0,{P(owner),p},{P(&a)})==P(&a));
    }
    void Load(FILE* f,U mode) {
        bvser32::Reader a(f);
        Bind(a,true);
        U obj=owners[2].Obj(),owner[2]{},result=0;
        a.Read(event,&result);Check(result==value);
        if (mode==0) a.Read(base,&owners[2]);
        if (mode==1) Call(0x692e60,{},{P(&a),obj,0,0});
        if (mode==2) Call(0x69a470,{},{P(&a),obj+4,1,0});
        Check(Call(0x7eb550,{P(owner),0,0,0,P(&a),P(&result)})==P(&a));
        Check(result==owners[0].Obj());
        Check(Call(0x7eadb0,{P(owner),P(&a),0,0,0,P(&result)})==P(&a) && !result);
    }
};
} // namespace formation
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return formation::Cases<formation::Original>(argc>1?std::atoi(argv[1]):512,"attacktypes32.tmp");
}
