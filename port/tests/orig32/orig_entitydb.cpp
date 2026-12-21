#include "unit_runtime.h"
#include "engine_stats.h"
#include "taskcounts.h"
#include "../entitydb_fixture.h"

namespace entitydb {
using bvser32::Word;
struct Deferred {
    U* vt;
    U value;
    static void __thiscall Erase(Deferred* self,U deleting) {
        Check(deleting==1);
        Print(self->value);
    }
    Deferred() { static U methods[]{0,0,P(reinterpret_cast<void*>(Erase))};vt=methods; }
};
struct Original {
    U raw[20]{},db=P(raw),sim[0xb00/4]{},head=P(sim)+0xae8;
    unit32::Entity objects[count];
    Original() {
        Check(Call(0x76cb10,{},{db})==db);
        Check(raw[19]==~0u && raw[6]==db+0x18 && raw[7]==raw[6]);
        U other[20]{};
        Call(0x76cb10,{},{P(other)});
        U entries=Call(0xefe00e,{},{60});
        other[12]=entries;other[13]=other[14]=entries+60;
        other[16]=Call(0xefe00e,{},{12});other[17]=other[18]=other[16]+12;
        auto e=objects[0].Obj();
        for (U i=0;i<3;++i) {
            U link=entries+20*i+8;
            Word(link)=0;Word(link+4)=0;Call(0x664000,{link,e});
        }
        Check(Word(e+4));
        Call(0x76cc90,{},{P(other)});
        Check(!Word(e+4));
        Word(head)=Word(head+4)=head;
        for (auto& e:objects) Word(e.Obj()+0x1a4)=P(sim);
    }
    void Allocate(U slot,U prefix) {
        U e=objects[slot].Obj(),id=0;
        Check(Call(0x76cd60,{},{db,P(&id),prefix})==P(&id));
        Print(id);Check(!Call(0x76ce10,{0,0,0,0,db},{id}));
        Word(e+0x190)=id;
        Call(0x76cdf0,{0,db},{id,e});
        Check(Call(0x76ce10,{0,0,0,0,db},{id})==e);
    }
    void Release(U slot) {
        auto e=objects[slot].Obj();
        U id=Word(e+0x190);
        Print(id);
        Call(0x76cf70,{db},{id});
        Check(!Call(0x76ce10,{0,0,0,0,db},{id}));
    }
    void Stats() {
        for (auto* name:names) {
            auto* item=stats32::Lookup(stats32::Get(),name,false);
            if (item) Check(item->mType==2 && !item->mMode);
            Print(item?U(item->mValue):~0u);
        }
    }
    void Tick(const std::array<bool,count>& live,U mask,U turn) {
        U members[count]{},n=0;
        U set[6]{P(set),P(set),P(members),0,P(members+count),P(members)};
        for (U i=0;i<count;++i) if (live[i]) {
            U e=members[n++]=objects[i].Obj();
            *reinterpret_cast<unsigned char*>(e+0x1a2)=(mask>>(i%32))&1;
        }
        set[3]=P(members+n);
        Call(0x76d000,{P(set),db});
        Deferred deferred[3];
        U end=raw[9];
        for (U i=0;i<3;++i) {
            deferred[i].value=turn*3+i;
            U node=Call(0xefe00e,{},{12});
            Word(node)=end;Word(node+4)=Word(end+4);Word(node+8)=P(deferred+i);
            Word(Word(end+4))=node;Word(end+4)=node;
            ++raw[10];
        }
        Call(0x76ce40,{},{db});
        Check(raw[10]==0 && Word(end)==end && Word(end+4)==end);
        for (U it=set[2];it!=set[3];it+=4) Print(Word(Word(it)+0x190));
        Call(0x76cc20,{P(set)});
    }
    void Range(U first,U last,U army=~0u) {
        U p=0,q=0;
        if (army==~0u) {
            Call(first,{P(&p),db});Call(last,{P(&q),db});
        } else {
            Call(first,{P(&p),army},{db});
            Call(last,{db,army,0,0,P(&q)});
        }
        while (p!=q) {
            Check(p!=raw[1]);Print(Word(p+12));
            Call(0x685aa0,{0,0,P(&p)});
        }
        std::putchar('/');
    }
    void Ranges(U army) {
        Range(0x76c5e0,0x76c600);
        Range(0x76c730,0x76c760);Range(0x76c680,0x76c6b0);
        Range(0x76c7e0,0x76c810);Range(0x76c890,0x76c8c0);
        Range(0x76c6e0,0x76c720,army);Range(0x76c630,0x76c670,army);
        Range(0x76c790,0x76c7d0,army);Range(0x76c840,0x76c880,army);
    }
    void Dirty() {
        Call(0x76d030,{db});
        while (Word(head+4)!=head) {
            auto node=Word(head+4);
            Print(Word(node-0x60+0x190));Call(0x76cc20,{node});
        }
    }
    ~Original() { Call(0x76cc90,{},{db}); }
};
} // namespace entitydb
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    taskcounts32::Prepare();bvser32::Redirect();
    return entitydb::Cases<entitydb::Original>(argc,argv);
}
