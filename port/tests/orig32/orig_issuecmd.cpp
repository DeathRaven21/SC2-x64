#include "command_queue.h"
#include "script_state.h"
#include "taskcounts.h"
#include "../issuecmd_fixture.h"

namespace issuecmd {
using bvser32::Word;
struct Members { U prev,next,first,end,cap,original,inlineValues[4]; };
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits{};
    static U __thiscall Lookup(Rules* r,const char* name);
    Rules() : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
static const Data* data;
U __thiscall Rules::Lookup(Rules* r,const char* name) {
    r->bits=data->mask[Category(name)];
    return P(r->category);
}
struct Transport {
    U* vt;
    U index;
    static bool __thiscall CanLoad(Transport* t,U bp) {
        Check(bp && Word(bp+0x5c)==Ordinal(passenger)); Show(0xb00+t->index);
        return (data->allowed>>t->index)&1;
    }
    Transport() {
        static U ops[12]{};
        ops[11]=P(reinterpret_cast<void*>(CanLoad));vt=ops;
    }
};
struct EntityDB {
    struct Node {
        Node *left,*parent,*right;
        U key,value;
        unsigned char color=1,nil=0;
    };
    U proxy=0;
    Node* head;
    U size;
    Node item{},end{};
    EntityDB() : head(&end) { end.nil=1; }
    void Index(U entity,bool present) {
        end.left=end.parent=end.right=present?&item:head;
        item.left=item.parent=item.right=head;
        item.key=Id(passenger);item.value=entity;size=present;
    }
};
static bool __cdecl Accept(U order,U unit,U clear,Members selection) {
    Show((selection.end-selection.first)/4);
    for (U it=selection.first;it!=selection.end;it+=4) Show(Word(Word(it)+0x190));
    Call(0x62ab00,{0,0,0,0,P(&selection)});
    return data->Accept(Word(unit+0x198),clear&255,Word(order+12));
}
struct Dispatch {
    U* vt;
    static void __thiscall Wake(Dispatch*) { Show(0xd00); }
    Dispatch() { static U ops[]{0,P(reinterpret_cast<void*>(Wake))};vt=ops; }
};
struct Original {
    Dispatch dispatch;
    script32::State vm;
    Rules rules;
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    EntityDB entities;
    U bp[count][32]{};
    unit32::Unit actors[count];
    Transport transports[count];
    cmdlist32::Command seeds[count];
    cmdqueue32::Queue queues[count],other[count];
    U members[count]{};
    Members selection{};
    cmd32::Command order{0};
    U sim=P(raw),db=P(commands);
    Original(const Data& d) {
        data=&d;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9cc)=P(&entities);Word(sim+0x9d0)=db;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        auto* x=order.values;
        x[0]=d.number;x[2]=d.insert;x[3]=d.type;x[5]=Id(passenger);
        selection.prev=selection.next=P(&selection);
        selection.first=selection.original=P(members);
        selection.end=P(members+passenger);selection.cap=P(members+count);
        for (U i=0;i<count;++i) {
            U u=actors[i].Obj();
            Word(u+0x84c)=Word(u+0x850)=P(&dispatch);Word(u+0x198)=Id(i);Word(u+0x1ac)=sim;
            Word(P(bp[i])+0x5c)=Ordinal(i);Word(u+0x19c)=P(bp[i]);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&d.x[i],4);
            std::memcpy(reinterpret_cast<void*>(u+0xb8),&d.z[i],4);
            Word(u+0x18c)=((d.building>>i)&1)|((d.dead>>i&1)<<8);
            Word(u+0x318)=(d.states>>(i*2)&3)<<2;
            if (d.motion) Word(u+0x758)=u;
            transports[i].index=i;
            if (!(d.blocked>>i&1)) Word(u+0x864)=P(transports+i);
            auto& q=queues[i];q.unit=u;q.dirty=false;
            auto& alt=other[i];alt.unit=u;alt.dirty=false;Word(u+0x760)=P(&alt);
            if (!(d.absent>>i&1)) Word(u+0x75c)=P(&q);
            if (d.alternate) std::swap(Word(u+0x75c),Word(u+0x760));
            U seed=P(seeds+i);
            Word(seed+0x40)=seedId;Word(seed+0x98)=2;
            Word(seed+0xf8)=Word(seed+0xfc)=seed+0xf8;
            Word(seed+0x100)=Word(seed+0x104)=Word(seed+0x10c)=seed+0x110;
            Word(seed+0x108)=seed+0x120;
            for (U k=0;k<d.sizes[i];++k) Call(0x7f9f00,{},{P(&q)+8,seed});
            if (i!=passenger) members[i]=u+8;
            else entities.Index(u+8,d.registered);
        }
    }
    void Run() {
        U c=Call(data->alternate?0x7ff210:0x7ff010,{0,P(&order),P(&selection)},{sim,U(data->clear)});
        Show(c!=0);Show(Word(db+12));Show(Word(sim+0x9d8));
        for (U i=0;i<count;++i) {
            auto& q=queues[i];
            U n=q.values.Size();
            Show(q.dirty);Show(other[i].dirty);Show(n);
            Show(n && c && q.values.At(0)==c);Show(n && c && q.values.At(n-1)==c);
        }
        Check(selection.end==P(members+passenger));
        if (c) {
            Show(Word(c+0x40));
            for (U it=Word(c+0x100);it!=Word(c+0x104);it+=4) Show(Word(Word(it)+0x190));
            for (auto& q:queues) Call(0x7fafc0,{},{P(&q)});
            Call(0x7f3070,{0,c},{1});
        }
        Check(!Word(db+12));
        for (U it=Word(db+0xcc4);it!=Word(db+0xcc8);it+=4) Show(Word(it));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto x:digest) Show(x);
        Call(0x7eb9a0,{},{db});
    }
};
} // namespace issuecmd

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned fn:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,
                      0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(fn);
    HookJump(0x7fd000,reinterpret_cast<void*>(issuecmd::Accept));
    int result=issuecmd::Cases<issuecmd::Original>(argc,argv);
    Call(0x109bca0); Call(0x109bc40); Call(0x109bbb0);
    return result;
}
