#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../skirmteam_fixture.h"

namespace skirmteam {
using namespace aibrain32;
struct Node {
    Node *left=this,*parent=this,*right=this;
    stats32::Text key{};
    U value=0;
    unsigned char color=1,nil=1;
};
struct Original {
    static inline Original* current;
    U sim[0x990/4]{},members[Armies]{};
    U armies[Armies][0x290/4]{},brains[Armies][0xe0/4]{},strategies[Armies][0xfc/4]{};
    U events[Armies][0x50/4]{},event[Armies][0xb8/4]{},response[Armies][0x34/4]{};
    U eventPtr[Armies]{},responsePtr[Armies]{},responseBP[0x90/4]{};
    U team[8]{},indexes[6]{},bases[Armies][0xac/4]{};
    Node head[Armies],node[Armies];
    unit32::Unit attacker;
    U bp[0x60/4]{};

    static void __stdcall ApplyResponse(U obj) {
        for (U j=0;j<Armies;++j) if (obj==P(current->response[j])) { Value(100+j);return; }
        std::abort();
    }
    category32::Category& Category(U j) {
        return *reinterpret_cast<category32::Category*>(P(event[j])+0x10);
    }
    U Bucket(U j) {
        U k=9;
        return Call(0x936b50,{0,0,P(&k),0,0,P(events[j])+0x24});
    }
    Original() {
        current=this;
        sim[0x938/4]=P(members);sim[0x93c/4]=P(members+Armies);
        Word(attacker.Obj()+0x19c)=P(bp);
        team[1]=P(indexes);
        for (U j=0;j<Armies;++j) {
            U e=P(events[j]),r=P(response[j]);
            Check(Call(0x9355c0,{},{e})==e);
            Category(j).Init();
            eventPtr[j]=P(event[j]);responsePtr[j]=r;
            U b=Bucket(j);
            Word(b+4)=P(eventPtr+j);Word(b+8)=Word(b+12)=P(eventPtr+j+1);
            event[j][0xac/4]=P(responsePtr+j);event[j][0xb0/4]=P(responsePtr+j+1);
            Word(r+0x18)=P(eventPtr+j);Word(r+0x1c)=P(eventPtr+j+1);Word(r+0x24)=P(responseBP);
            members[j]=P(armies[j]);
            armies[j][0]=0x137c9bc;
            armies[j][0x268/4]=P(sim);armies[j][0x26c/4]=P(brains[j]);
            strategies[j][0x4c/4]=P(brains[j]);
            strategies[j][0x60/4]=e;
            strategies[j][0x74/4]=P(team);
            brains[j][0x34/4]=members[j];
            node[j].left=node[j].right=node[j].parent=&head[j];
            head[j].left=head[j].right=head[j].parent=&node[j];
            node[j].nil=0;node[j].value=P(bases[j]);
            strategies[j][0x58/4]=P(&head[j]);strategies[j][0x5c/4]=1;
        }
    }
    ~Original() {
        for (U j=0;j<Armies;++j) {
            Category(j).Reset();
            U b=Bucket(j);
            Word(b+4)=Word(b+8)=Word(b+12)=0;
            Call(0x9357b0,{},{P(events[j])});
        }
    }
    void Prepare(Trial t) {
        for (U j=0;j<t.Count();++j) indexes[j]=t.At(j);
        team[2]=P(indexes+t.Count());
        for (U j=0;j<Armies;++j) {
            armies[j][0x1e8/4]=!t.Active(j);
            brains[j][0xd4/4]=t.HasStrategy(j) ? P(strategies[j]):0;
            bases[j][0xa0/4]=Bits(t.X(j));
            auto& c=Category(j);
            c.Reset();c.Init();
            for (U k=0;k<Armies;++k) if ((t.Mask(j)>>k)&1) c.Add(Ordinals[k]);
            event[j][2]=event[j][0x38/4]=response[j][2]=response[j][4]=0;
            event[j][0xa0/4]=(t.i+j)%4;
            responseBP[0x6c/4]=t.i%3;
        }
    }
    void Query(float x) {
        float p[3]{x,0,0};
        Value(Call(0x977410,{},{P(team),members[0],P(p)})&255);
    }
    void Damage(U ordinal) {
        bp[0x5c/4]=ordinal;
        Call(0x9362f0,{P(events[0])},{attacker.Obj()});
        if ((team[2]-team[1])/4>1) Call(0x9776b0,{0,P(team)},{members[0],attacker.Obj()});
    }
    void Dump() {
        for (U j=0;j<Armies;++j) {
            Value(event[j][2]);Value(event[j][0x38/4]);Value(response[j][2]);Value(response[j][4]);
        }
    }
};
} // namespace skirmteam

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0x934e20,reinterpret_cast<void*>(skirmteam::Original::ApplyResponse));
    return skirmteam::Cases<skirmteam::Original>(argc,argv);
}
