#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "skirm_resource.h"
#include "../skirmchoice_fixture.h"

namespace skirmchoice {
using namespace aibrain32;
struct Node {
    Node *left=this,*parent=this,*right=this;
    stats32::Text key{};
    U value=0;
    unsigned char color=1,nil=1;
};
struct Original {
    static inline Original* current;
    Trial trial{};
    U army[4]{},brain[0xf8/4]{},sim[0x928/4]{},strategy[0xfc/4]{},base[0xb8/4]{},manager[0x84/4]{};
    U conditions[0x28/4]{},status[4][0x114/4]{},entries[4]{},rng[627]{};
    U items[N][0x64/4]{},pointers[N]{},bp[N][0xe8/4]{};
    U itemVT[5]{},bpVT[6]{},groups[3][4]{},ids[3][2]{};
    Node head,node;
    unit32::Unit unit;
    static U __thiscall AsEngineer(U* obj) { return obj[1] ? P(obj):0; }
    static bool __thiscall Eligible(U* obj,U u) {
        Check(u==current->unit.Obj());
        U j=obj[0x38/4];
        Value(100+j);
        return current->trial.Eligible(j);
    }
    static bool __stdcall Evaluate(U entry,U brain,U unit) {
        Check(entry==P(current->status[2]) && brain==P(current->brain) && unit==current->unit.Obj());
        bool result=current->trial.Dynamic();
        Word(entry+0xec)=result;
        return result;
    }
    static void Text(U dst,const char* key) {
        auto& s=*reinterpret_cast<stats32::Text*>(dst);
        s.size=std::strlen(key);s.capacity=15;
        std::memcpy(s.small,key,s.size+1);
    }
    Original() {
        current=this;
        army[2]=3;
        base[0x34/4]=P(brain);
        brain[0x34/4]=P(army);
        brain[0xcc/4]=P(sim);brain[0xd0/4]=P(conditions);brain[0xd4/4]=P(strategy);
        sim[0x924/4]=P(rng);
        strategy[0xe4/4]=P(&head);
        node.left=node.right=node.parent=&head;node.nil=0;
        head.left=head.right=head.parent=&node;
        Text(P(&node.key),"pool");
        conditions[0x18/4]=P(brain);
        conditions[0x20/4]=P(entries);conditions[0x24/4]=P(entries+4);
        for (U j=0;j<4;++j) entries[j]=P(status[j]);
        for (U j=0;j<4;++j) status[j][0xe8/4]=j*7;
        status[2][0x110/4]=1;
        bpVT[5]=P(reinterpret_cast<void*>(AsEngineer));
        itemVT[2]=P(reinterpret_cast<void*>(Eligible));
        manager[0x18/4]=P(brain);
        manager[0x20/4]=P(pointers);manager[0x24/4]=P(pointers+N);
        for (U j=0;j<N;++j) {
            pointers[j]=P(items[j]);
            items[j][0]=P(itemVT);items[j][1]=P(brain);
            Text(pointers[j]+8,("item"+std::to_string(j)).c_str());
            items[j][0x38/4]=j;
            items[j][0x48/4]=P(bp[j]);
            items[j][0x50/4]=P(groups);
            bp[j][0]=P(bpVT);
            Text(P(bp[j])+0x78,j%2 ? "pool":"other");
        }
        for (U j=0;j<3;++j) {
            groups[j][1]=P(ids[j]);groups[j][2]=P(ids[j]+(j ? 1:2));
        }
    }
    void Prepare(Trial t) {
        trial=t;
        Call(0x411510,{t.Seed(),0,P(rng)});
        sim[0x920/4]=t.Tick();
        strategy[0xf0/4]=2;strategy[0xf4/4]=t.i%4;
        node.value=t.i%5;
        for (U j=0;j<4;++j) status[j][0xec/4]=t.Cached(j);
        for (U j=0;j<3;++j)
            for (U k=0;k<2;++k) ids[j][k]=t.Index(j,k);
        for (U j=0;j<N;++j) {
            U* p=items[j];
            p[0x40/4]=U(t.Priority(j));
            p[0x44/4]=U(t.Shared(j))<<8;
            p[0x54/4]=P(groups+t.Groups(j));
            p[0x5c/4]=(t.i+j)%3;p[0x60/4]=(t.i+3*j)%4;
            auto* b=bp[j];
            b[1]=t.Engineer(j);b[0xe4/4]=t.Startup(j);
            b[0x64/4]=U(t.Announce(j))<<8;
            b[0x6c/4]=t.Limit(j);b[0x70/4]=t.Maximum(j);
        }
    }
    void Test(U j) {
        U valid=Call(0x947ab0,{},{pointers[j],unit.Obj()})&255;
        Check(valid==(items[j][0x44/4]&255));Value(valid);
    }
    void Pick(bool factory) {
        U p=Call(factory ? 0x94eaa0:0x94e030,{0,P(manager)},{unit.Obj()});
        U j=0;
        while (j<N && pointers[j]!=p) ++j;
        Check(!p || j<N);
        Value(j);Value(rng[624]);
    }
    void Undo(U j) {
        Word(unit.Obj()+0x884)=j<N ? pointers[j]:0;
        Call(0x91f1f0,{unit.Obj()},{P(base)});
        Value(strategy[0xf4/4]);
        if (j<N) Value(items[j][0x60/4]);
    }
};
} // namespace skirmchoice

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    Call(0x1084120);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    HookJump(0x928c50,reinterpret_cast<void*>(skirmchoice::Original::Evaluate));
    return skirmchoice::Cases<skirmchoice::Original>(argc,argv);
}
