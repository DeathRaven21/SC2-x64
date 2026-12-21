#include "command_build.h"
#include "spatial_entities.h"
#include "../patrolscan_fixture.h"

namespace patrolscan {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U parent,captured,kind;
static void __cdecl Repair(U task,U unit) {
    Check(task==parent);captured=unit+8;kind=1;
}
static void __cdecl Reclaim(U task,const U* target) {
    Check(task==parent && target[0]==1 && target[1]);captured=target[1]-4;kind=2;
}
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=0;
    const Data& data;
    static U __thiscall Lookup(Rules* r,const char* name) {
        r->bits=r->data.Mask(name);
        return P(r->category);
    }
    explicit Rules(const Data& d) : vt(methods),data(d) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Navigator {
    U* vt;
    static void __thiscall Moving(Navigator*,bool value) { Show(0x300+value); }
    Navigator() {
        static U slots[18]{};
        slots[17]=P(reinterpret_cast<void*>(Moving));vt=slots;
    }
};
struct Original {
    spatial32::Space space{64,64};
    unit32::Unit units[7];
    unit32::Entity props[3];
    U owner=units[6].Obj();
    Rules rules;
    Navigator nav;
    U heights[3]{0,65,65};
    U sim[0x9d0/4]{},map[0x1578/4]{0,0,0,0,64,64},bp[count+1][0x300/4]{};
    U army[3][0x280/4]{},enemy=2,taskWords[0xe8/4]{},task=P(taskWords);
    U refs[count]{};
    static void Init() {
        cmdbuild32::Register();spatial32::Prepare();
        Call(0x1073780);
        HookJump(0x6c4a00,reinterpret_cast<void*>(Repair));
        HookJump(0x6f1e50,reinterpret_cast<void*>(Reclaim));
    }
    static void Finish() { cmdbuild32::Finish(); }
    U Index(U e) const {
        if (!e) return ~0u;
        for (U i=0;i<count;++i) if (refs[i]==e) return i;
        std::abort();
    }
    explicit Original(const Data& d) : rules(d) {
        sim[0x8d0/4]=P(map);map[0]=P(heights);
        sim[0x8cc/4]=P(&rules);
        sim[0x928/4]=P(&space);
        for (U i=0;i<3;++i) {
            army[i][0]=0x137c9bc;
            army[i][2]=i;
        }
        U a=P(army);
        Word(a+0x128)=P(&enemy);Word(a+0x12c)=P(&enemy)+4;
        Byte(a+0x194)=1;
        Word(a+0x1ec)=Bits(27);Word(a+0x1f0)=Bits(32);
        Word(a+0x1fc)=Bits(3);Word(a+0x200)=Bits(-2);
        Word(a+0x1f4)=d.rush;Word(a+0x1f8)=Bits(d.limit);
        Word(owner+0x1ac)=P(sim);Word(owner+0x1b0)=a;
        Word(owner+0x19c)=P(bp[count]);
        Word(owner+0x690+0x74)=Bits(d.radius);
        Word(owner+0x690+0xa8)=d.capabilities;
        Word(owner+0x858)=P(&nav);
        std::memcpy(reinterpret_cast<void*>(owner+0xb0),&d.center,12);
        for (U i=0;i<count;++i) {
            const auto& item=d.items[i];
            U e=refs[i]=i<6?units[i].Entity():props[i-6].Obj();
            if (i>=6) Word(e)=0x137bf74;
            Word(e+0x190)=0x81234560u+(i*7)%11;
            Word(e+0x194)=P(bp[i]);bp[i][0x5c/4]=i;
            Word(e+0x1a4)=P(sim);Word(e+0x1a8)=P(army[item.army]);
            if (i<6) {
                Word(e+0x310)=item.state;Word(e+0x314)=item.noEngineer?0:1u<<22;
                Word(e+0x308)=item.priority;
                Byte(e+0x184)=item.built;Byte(e+0x185)=item.dead;
                Word(e+0x14c)=item.air?16:1;
                Word(e+0x8c)=Bits(item.hp);Word(e+0x90)=Bits(item.maximum);
            }
            space.Add(e,i<6?0x100:0x200);
            Vec box[2]{item.p,item.p};
            space.Update(e,&item.p,box);
            if (!item.moving) std::memcpy(reinterpret_cast<void*>(e+0xc4),&item.p,12);
        }
        Call(0x6ecdd0,{0,0,0,0,task});
        Word(task+0x1c)=owner;Word(task+0x20)=P(sim);Word(task+0x48)=parent=P(this);
        Byte(task+0x7a)=d.aggressive;
    }
    void Insert(U index) {
        U out[2]{};
        Call(0x681f00,{},{task+0xc0,P(out),refs[index]});
        Show((out[0]-Word(task+0xc8))/4);Show(out[1]&255);
    }
    void State() {
        for (U p=Word(task+0xc8);p<Word(task+0xcc);p+=4) Show(Index(Word(p)));
    }
    void Scan(Vec p) {
        Show(Index(Call(0x6ed8d0,{},{task,Bits(p.x),Bits(p.y),Bits(p.z)})));
    }
    void Interrupt() {
        captured=kind=0;
        Byte(task+0x78)=1;
        Show(Call(0x6ee100,{0,0,0,0,task})&255);
        Show(Byte(task+0x78));Show(kind);Show(Index(captured));
        State();
    }
    ~Original() {
        Call(0x6ece60,{},{task});
        for (auto e:refs) { Check(!Word(e+4));space.Remove(e); }
    }
};
} // namespace patrolscan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return patrolscan::Cases<patrolscan::Original>(argc,argv);
}
