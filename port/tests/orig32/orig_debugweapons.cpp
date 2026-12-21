#include "army_console.h"
#include "blueprint_types.h"
#include "debug_draw.h"
#include "unit_runtime.h"
#include "../debugweapons_fixture.h"

namespace debugweapons {
using bvser32::Word;
struct Attacker {
    U table,count,calls=0;
    U weapons[slots][0x110/4]{};
    static U __thiscall Count(Attacker* a) { return a->count; }
    static U __thiscall Get(Attacker* a,U i) { ++a->calls; Check(i<a->count); return P(a->weapons[i]); }
    explicit Attacker(U n) : count(n) {
        static U vt[]{0,0,0,0,0,0,P(reinterpret_cast<void*>(Count)),P(reinterpret_cast<void*>(Get))};
        table=P(vt);
    }
};
struct DB {
    struct Node {
        Node *left,*parent,*right;
        U id,entity;
        unsigned char color,nil;
    };
    U unused=0;
    Node* head=&sentinel;
    U count=3;
    Node sentinel{},nodes[3]{};
    DB() {
        sentinel.nil=1;
        sentinel.parent=sentinel.left=nodes;
        sentinel.right=nodes+2;
        for (U i=0;i<3;++i) {
            auto& x=nodes[i];
            x.left=&sentinel;
            x.right=i<2 ? &x+1 : &sentinel;
            x.parent=i ? &x-1 : &sentinel;
        }
    }
};
struct Original {
    static inline U type;
    U sim[0xb50/4]{},army[0x274/4]{},body[0x900/4]{},names[slots][0x308/4]{},arcs[slots][0xcc/4]{};
    U labels[slots]{};
    unit32::Unit units[3];
    Attacker attacker;
    DB db;
    static void Init() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        for (U fn:{0xb5edb0,0xb5ec70,0x1077050,0x1077070,0x1077100}) Call(fn);
        type=bptest::Describe(0x154c368,12);
        bptest::CheckObject(type,bvser32::Lookup(0x154c1bc));
        bptest::Constructors(type);
        U ref[2]{};
        Call(0x7357a0,{},{P(ref)});
        U obj=ref[0];
        for (U value:{obj,0u}) {
            Check(Call(0x735950,{value,0,0,0,P(ref)})==P(ref) && ref[0]==value && ref[1]==type);
        }
        Call(0x7357f0,{},{obj});
        Call(0x7357f0,{},{0});
        Call(0x735810,{},{P(ref),0});
        Check(!ref[0] && ref[1]==type);
        auto label=reinterpret_cast<const char*>(Call(0x733520,{type}));
        auto help=reinterpret_cast<const char*>(Call(0x733540,{type}));
        std::printf("%s|%s\n",label,help);
    }
    explicit Original(const Case& c) : attacker(c.count) {
        floats::Print(CallF(0x735b30,{},{floats::Bits(c.rotation[1])}));
        Word(P(army)+0x168)=c.color;
        Word(P(sim)+0x9cc)=P(&db);
        Word(P(body)+0x8e4)=P(labels);
        for (U i=0;i<c.count;++i) {
            auto& w=c.weapons[i];
            auto p=P(attacker.weapons[i]);
            labels[i]=P(names[i]);
            stats32::Init(*reinterpret_cast<stats32::Text*>(labels[i]+0x2e8),w.label.c_str());
            Word(P(arcs[i])+0xc4)=floats::Bits(w.center);
            Word(P(arcs[i])+0xc8)=floats::Bits(w.range);
            Word(p+0x48)=P(arcs[i]);
            Word(p+0x10c)=w.enabled;
            Word(p+0xc0)=floats::Bits(w.minimum);
            Word(p+0xc4)=floats::Bits(w.maximum);
            std::memcpy(reinterpret_cast<void*>(p+0xe4),&w.offset,12);
        }
        auto add=[&](U i,U id,bool active) {
            U u=units[i].Obj();
            Word(u+0x1b0)=P(army);
            Word(u+0x198)=db.nodes[i].id=id;
            Word(u+0x19c)=P(body);
            db.nodes[i].entity=u+8;
            auto p=c.position;
            if (id==1) p.x+=9;
            std::memcpy(reinterpret_cast<void*>(u+0xa0),c.rotation,16);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&p,12);
            if (active) Word(u+0x848)=P(&attacker);
        };
        add(1,0x123456,c.active);
        add(0,1,c.twice);
        add(2,0x10000000,true);
    }
    void Draw() {
        U ref[2]{},item[3]{};
        Call(0x735810,{},{P(ref),P(item)});
        Call(bvser32::Slot(P(item),3),{0,P(item)},{P(sim)});
        Call(0x735860,{},{P(item)});
        auto* q=reinterpret_cast<debugdraw::Queue*>(Word(P(sim)+0x9bc));
        Check(q);
        Show(attacker.calls,q->lines.begin,q->lines.begin ? U(q->lines.end-q->lines.begin) : 0,
             q->labels.begin,q->labels.begin ? U(q->labels.end-q->labels.begin) : 0);
    }
    ~Original() {
        armyconsole32::FreeCanvas(P(sim));
        for (U i=0;i<attacker.count;++i) Call(0x4034a0,{0,labels[i]+0x2e8});
    }
    static void Finish() {
        U data[0xa8/4]{};
        Call(0x72c2e0,{0,0,P(data)});
        data[0]=Word(type);
        Check(Call(0x734b30,{0,P(data)},{0})==P(data) && data[0]==0x131f4a4);
        Call(0x10aba10);
        Check(Word(type)==0x131f4a4 && !Word(type+0x2c));
    }
};
} // namespace debugweapons
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return debugweapons::Run<debugweapons::Original>(argc,argv);
}
