#include "unit_runtime.h"
#include "../cmdtarget_fixture.h"

namespace cmdtarget {
using namespace bvser32;

struct Category {
    U ignored[2]{},offset=1,unused=0,words[4]{},bits[3]{};
    void Set(U mask) {
        words[0]=P(bits); words[1]=P(bits+3);
        for (auto& b:bits) b=mask;
    }
};
struct Rules {
    U* vtable;
    U table[51]{},calls=0;
    Category mobile,upgrade;
    static U __thiscall Lookup(Rules* self,const char* name) {
        ++self->calls;
        if (!std::strcmp(name,"MOBILE")) return P(&self->mobile);
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        return P(&self->upgrade);
    }
    Rules() : vtable(table) { table[50]=P(reinterpret_cast<void*>(&Lookup)); }
};
struct Node {
    Node *left,*parent,*right;
    U key,value;
    unsigned char color=1,nil=0;
};
struct DB {
    U proxy=0;
    Node* head;
    U count=3;
    Node nodes[3]{},end{};
    DB() : head(&end) {
        end.nil=1;
        end.left=nodes; end.parent=nodes+1; end.right=nodes+2;
        for (U i=0;i<3;++i) {
            auto& n=nodes[i];
            n.key=ids[i];
            n.left=i==1?nodes:head;
            n.right=i==1?nodes+2:head;
            n.parent=i==1?head:nodes+1;
        }
    }
};
struct Target32 {
    U type=0,owner=0,next=0;
    Vec position{};
    U bone=U(-1),mobile=0;
    ~Target32() { Call(0x664000,{P(&owner),0}); }
};
static_assert(sizeof(Target32)==32 && sizeof(Node)==24);

struct Original {
    Rules rules;
    U sim[0x9d0/4]{},bp[0x300/4]{},rng[625]{},names[3][7]{};
    DB db;
    unit32::Entity plain;
    unit32::Unit unit;
    U blip[0x320/4]{};
    U objects[3]{plain.Obj(),unit.Entity(),P(blip)};
    static void Setup() { Redirect(); Call(0x10671e0); }
    explicit Original(const Data& d) {
        Word(P(sim)+0x8cc)=P(&rules);
        Word(P(sim)+0x924)=P(rng);
        Word(P(sim)+0x9cc)=P(&db);
        Call(0x411580,{d.seed,0,P(rng)});
        Word(P(bp)+0x5c)=d.ordinal;
        Word(P(bp)+0xb4)=floats::Bits(d.sizeY);
        std::memcpy(reinterpret_cast<void*>(P(bp)+0xd0),&d.offset,12);
        Word(P(bp)+0xdc)=0x0502; Word(P(bp)+0xec)=0x0703;
        Word(P(bp)+0x2c8)=P(names);
        Word(P(bp)+0x2cc)=P(names)+d.count*28;
        for (U j=0;j<d.count;++j) {
            std::strcpy(reinterpret_cast<char*>(names[j]+1),Name(j));
            names[j][5]=std::strlen(Name(j));
            names[j][6]=15;
        }
        rules.mobile.Set(d.flags); rules.upgrade.Set(d.seed);
        blip[0]=0x136715c;
        for (U i=0;i<3;++i) {
            auto e=objects[i];
            db.nodes[i].value=e;
            Word(e+0x190)=ids[i];
            Word(e+0x194)=P(bp);
            Word(e+0x1a4)=P(sim);
            std::memcpy(reinterpret_cast<void*>(e+0x98),&d.current,28);
            std::memcpy(reinterpret_cast<void*>(e+0x1ac),&d.pending,28);
            *reinterpret_cast<unsigned char*>(e+0x185)=(d.flags>>i)&1;
            *reinterpret_cast<unsigned char*>(e+0x187)=(d.flags>>(i+4))&1;
            Word(e+0x14c)=d.flags&(1u<<(i+8)) ? 16:1;
        }
        if (d.flags&256) Call(0x630860,{P(blip)+0x2cc,0,0,0,unit.Obj()});
        std::memcpy(reinterpret_cast<void*>(P(blip)+0x2d8),&d.blip,12);
    }
    void CheckOrders() {
        U cmd[0x180/4]{};
        Word(P(cmd)+0x3c)=P(sim);
        Word(P(cmd)+0x5c)=P(bp);
        for (U type:{9,10,12}) {
            Word(P(cmd)+0x98)=type;
            Show(Call(0x7f4210,{P(cmd)})&255);
        }
    }
    void Trace(Target32& t) {
        U p=P(&t);
        Show(t.type); Show(t.bone); Show(t.mobile&255);
        Show(Call(0x6a0fb0,{0,0,0,0,p})&255);
        Show(Call(0x6a14c0,{0,p})&255);
        Show(Call(0x6a14e0,{p})&255);
        Show(Call(0x6a1510,{0,0,0,0,p})&255);
        U resolved=Call(0x6a1400,{0,0,0,0,p});
        Show(resolved?Word(resolved+0x190):0);
        floats::Print(t.position);
        Target snapshot{};
        Check(Call(0x6a0d60,{P(&snapshot),p})==P(&snapshot));
        floats::Print(snapshot);
        for (U j:{0,1}) {
            Vec value{};
            Check(Call(0x6a1030,{P(&value),p},{j})==P(&value));
            floats::Print(value);
        }
        U cell=0,box[4]{};
        Check(Call(0x6a11c0,{p,0,0,0,P(&cell)})==P(&cell));
        floats::Print(cell);
        Check(Call(0x6a12d0,{p,0,0,0,P(box)})==P(box));
        floats::Print(box);
    }
    void Targets(const Data& d) {
        Target32 empty,none;
        Check(Call(0x6574d0,{},{P(&none)})==P(&none));
        Trace(empty); Trace(none);
        Target32 point;
        Call(0x6a0b70,{P(&point),P(&d.input.pos)});
        Trace(point);
        Target32 from,copy;
        Check(Call(0x6a0ba0,{},{P(&from),P(&d.input),P(sim)})==P(&from));
        Trace(from);
        for (U e:objects) {
            Target32 t;
            Check(Call(0x6574d0,{0,e},{P(&t)})==P(&t));
            Trace(t);
            Call(0x6926e0,{P(&copy),0,0,0,P(&t)});
            Trace(copy);
            Show(Call(0x6a1460,{P(&from),0,P(&t)})&255);
            Show(Call(0x6a1460,{P(&copy),0,P(&t)})&255);
            Call(0x6926e0,{P(&copy),0,0,0,P(&copy)});
            Call(0x6a0e90,{P(&copy)});
            Show(copy.bone);
            Call(0x6926e0,{P(&copy),0,0,0,P(&none)});
        }
        unit32::Entity expired;
        Word(expired.Obj()+0x1a4)=P(sim);
        std::memcpy(reinterpret_cast<void*>(expired.Obj()+0x98),&d.current,28);
        Target32 stale;
        Call(0x6574d0,{0,expired.Obj()},{P(&stale)});
        Call(0x664000,{P(&stale.owner),0});
        Trace(stale);
    }
    void Finish() {
        for (auto p:objects) Check(!Word(p+4));
        Show(rules.calls); Show(Call(0x4114a0,{0,0,P(rng)}));
    }
};
} // namespace cmdtarget
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdtarget::Cases<cmdtarget::Original>(argc>1?std::atoi(argv[1]):256);
}
