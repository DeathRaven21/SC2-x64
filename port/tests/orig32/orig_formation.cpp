#include "blueprint_types.h"
#include "../formation_fixture.h"

namespace formation {
using namespace bvser32;
static U status,instance,channel,listener,derived[25];
struct Ring {
    Ring *prev=this,*next=this;
    void Remove() { Call(0x626510,{P(this)}); }
    void Add(Ring& node) {
        node.Remove();
        node.prev=prev;
        node.next=this;
        prev->next=&node;
        prev=&node;
    }
};
struct Instance { U ignored[2]{}; Ring head; };
struct Entry { U vt; Ring link; };
// CUnitMoveTask contains the formation listener as its +0x3c base. This
// stand-in uses the original type descriptors for pointer adjustment only.
struct Derived { U words[15]{}; Entry entry; };
static_assert(sizeof(Entry)==12 && sizeof(Instance)==16 && sizeof(Derived)==72);
struct Original {
    Instance queues[3];
    Derived objects[count]{};
    U refs[count][2]{};
    Original() {
        for (U i=0;i<count;++i) {
            auto& obj=objects[i];
            obj.words[0]=0x1369d9c;
            obj.entry.vt=(i%2) ? 0x1369db0:0x1369d94;
            refs[i][0]=(i%2) ? P(&obj):P(&obj.entry);
            refs[i][1]=(i%2) ? P(derived):listener;
            U ref[2]{};
            Call(0x6269a0,{},{P(ref),P(&obj.entry)});
            Check(ref[0]==refs[i][0] && ref[1]==refs[i][1]);
        }
    }
    static void Init() {
        Redirect();
        for (U f:{0x106bf70,0x106bf90,0x106bfb0,0x106bff0,0x106c010,0xb661b0}) Call(f);
        status=bptest::Describe(0x153ef94,4);
        instance=bptest::Describe(0x153efbc,16);
        channel=bptest::Describe(0x153efe4,8);
        listener=bptest::Describe(0x153f020,12);
        std::printf("%s",reinterpret_cast<char*>(Word(status+0x64)));
        for (U p=Word(status+0x6c);p!=Word(status+0x70);p+=8)
            Name(reinterpret_cast<char*>(Word(p+4)),int(Word(p)));
        std::puts("");
        Check(Word(Word(instance+0x2c)+8)==8);
        Call(0xb5cb00,{0,P(derived)});
        derived[0]=Word(instance);
        derived[1]=0x101;
        derived[2]=sizeof(Derived);
        Call(0x6ebf00,{},{P(derived)});
        Call(0xb5c470,{},{0x1548ccc,P(derived)});
        Check(Lookup(0x1548ccc)==P(derived));
    }
    static void Finish() {
        Call(Slot(P(derived),2),{0,P(derived)},{0});
        for (U t:{instance,channel,listener}) bptest::ReleaseType(t);
        U data[30]{};
        Call(0x41f430,{},{P(data)});
        data[0]=Word(status);
        Call(Slot(status,2),{0,P(data)},{0});
        Check(data[0]==0x131f4a4);
        for (U f:{0x10a4650,0x10a4680,0x10a46b0,0x10a4710,0x10a4620,0x10a45c0,0x10a45b0}) Call(f);
    }
    void Add(U queue,U slot) { queues[queue].head.Add(objects[slot].entry.link); }
    void Remove(U slot) { objects[slot].entry.link.Remove(); }
    void Trace() {
        for (auto& q:queues) {
            std::putchar('[');
            U n=0;
            for (auto* p=q.head.next;p!=&q.head;p=p->next) {
                Check(++n<=count && p->next->prev==p);
                U j=0;
                while (j<count && &objects[j].entry.link!=p) ++j;
                Check(j<count);
                Show(j);
            }
            std::putchar(']');
        }
    }
    void Save(FILE* f,U mode) {
        Writer w(f);
        for (auto& ref:refs) Call(0xb67050,{P(ref),0,0,0,0,P(&w)});
        if (mode==0) w.Write(instance,&queues[0]);
        if (mode==1) Call(0x626040,{},{P(&w),P(&queues[0]),0,0});
        if (mode==2) Call(0x6263a0,{},{P(&w),P(&queues[0].head),1,0});
    }
    void Load(FILE* f,U mode) {
        Reader r(f);
        for (auto& ref:refs) Call(0xb668c0,{0,0,0,0,0,P(&r)},{P(ref)});
        if (mode==0) r.Read(instance,&queues[2]);
        if (mode==1) Call(0x626030,{},{P(&r),P(&queues[2]),0,0});
        if (mode==2) Call(0x6262c0,{},{P(&r),P(&queues[2].head),1,0});
    }
};
} // namespace formation
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return formation::Cases<formation::Original>(argc>1?std::atoi(argv[1]):256,"formation32.tmp");
}
