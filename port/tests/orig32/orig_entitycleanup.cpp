#include "entity_spawn.h"
#include "../entitycleanup_fixture.h"

namespace teardown {
using spawn32::Word;
static void Release(char id) {
    Check(taskcounts32::Count(0x763d10)==1);
    Event(id);
}
static void __thiscall Dispose(U p) {
    Check(!Word(p+4));
    Release(char(Word(p+12)));
}
static void __thiscall Destroy(U p) { Check(!Word(p+8)); }
struct Ref {
    U methods[3]{0,P(reinterpret_cast<void*>(Dispose)),P(reinterpret_cast<void*>(Destroy))};
    U vptr=P(methods),strong=0,weak=1,id;
    explicit Ref(char c) : id(U(c)) {}
    void Put(U slot) {
        Word(slot+4)=P(&vptr);
        ++strong;
    }
    ~Ref() { Check(!strong); }
};
static U Allocate(char id,U size) {
    auto* ptr=std::calloc(1,size);
    Watch(id,ptr);
    return P(ptr);
}
static void Vector(U slot,char id,U count,U stride) {
    U size=count*stride,start=size?Allocate(id,size):0;
    Word(slot+4)=start;
    Word(slot+8)=Word(slot+12)=start+size;
}
static void ClearVector(U slot,U routine) {
    Call(routine,{0,0,0,0,slot});
    Check(!Word(slot+4) && !Word(slot+8) && !Word(slot+12));
}

// Walk the original unwind map without throwing across the two runtimes.
static void Unwind(U e) {
    ClearVector(e+0x2b8,0x762860);
    Call(0x61b4a0,{e+0x2ac});
    Call(0x762c30,{e+0x2a8});
    Call(0x762bf0,{e+0x2a4});
    Call(0x4034a0,{0,e+0x288});
    ClearVector(e+0x278,0x76c4a0);
    Call(0x41f710,{0,e+0x264});
    Call(0x762b40,{e+0x248});
    Call(0x762ac0,{e+0x234});
    Call(0x5474e0,{0,0,0,0,e+0x218});
    Call(0x6a2380,{0,e+0x1ec});
    ClearVector(e+0x1dc,0x699330);
    Call(0x762a60,{e+0x1d4});
    Call(0x762a10,{e+0x1c8});
    Call(0x621170,{},{e+0x70});
    Call(0x7629e0);
    Call(0x408150,{0,e+0x34});
    Call(0x762800,{e+0x60});
    Check(Word(e+0x60)==e+0x60 && Word(e+0x64)==e+0x60);
    Call(0x75d740,{e+0x4c});
    Call(0x4fb400,{},{e});
}
struct Original : spawn32::World {
    U e=0,id=0;
    Case c{};
    static inline Original* current;
    static U __thiscall Delete(U p,U flags) {
        Check(flags==1);
        char tag=char(Word(p+4));
        if (tag=='M') {
            U obj=current->e;
            Check(!current->Find(current->id) && Word(obj+0x64)!=obj+0x60);
            Check(!Word(obj+0x2bc));
            Check(bool(Word(obj+0x2a4))==bool(current->c.mask&Physics));
            Check(bool(Word(obj+0x234))==bool(current->c.mask&Intel));
            Check(bool(Word(obj+0x27c))==bool((current->c.mask&Lights) && current->c.records));
        }
        Release(tag);
        return p;
    }
    Original() {
        current=this;
        // Temporary vector in the SScroller archive load callback.
        U loadInfo=Word(Word(0x8ae869)+1),loadMap=Word(loadInfo+8);
        Check(Word(loadInfo)==0x19930522 && Word(loadInfo+4)==1);
        U cleanup=Word(loadMap+4)+3;
        Check((Word(cleanup)&255)==0xe9 && cleanup+5+Word(cleanup+1)==0x762920);
        for (U op:{0x75e140,0x75dc80}) {
            U info=Word(Word(op+3)+1),map=Word(info+8);
            Check(Word(info)==0x19930522 && Word(info+4)==20);
            U expected[20]{0,0,0x762800,0,0x7629e0,0,0x762a10,0x762a60,0,
                            0,0,0x762ac0,0x762b40,0,0x76c4a0,0,0x762bf0,
                            0x762c30,0,0x762860};
            for (U i=0;i<20;++i) if (expected[i]) {
                U jmp=Word(map+8*i+4)+(i==4 ? 0 : i==2 ? 6 : i==14 || i==19 ? 9 : 8);
                Check(Word(map+8*i)==i-1 && (Word(jmp)&255)==0xe9);
                Check(jmp+5+Word(jmp+1)==expected[i]);
            }
        }
    }
    void Test(Case scenario) {
        c=scenario;
        U temp[4]{};
        Vector(P(temp),'T',c.temp,44);
        ClearVector(P(temp),0x762920);
        unit32::Entity storage;
        e=storage.Obj();
        id=Allocate(0);
        Check(Call(0x75dc80,{0,0,0,0,0,sim},{e,id,0x800})==e);
        U methods[3]{0,0,P(reinterpret_cast<void*>(Delete))},sensors[9][2]{},motor[]{P(methods),'M'};
        Ref models('L'),pose('A'),mesh('V');
        if (c.mask&History) Word(e+0x1c8)=teardown::Allocate('H',0x2c0);
        if (c.mask&Collision) Word(e+0x1d4)=teardown::Allocate('C',32);
        if (c.mask&Intel) {
            auto intel=Word(e+0x234)=teardown::Allocate('I',48);
            for (U i=0;i<9;++i) if (c.sensors&(1u<<i)) {
                sensors[i][0]=P(methods);
                sensors[i][1]='0'+i;
                Word(intel+i*4)=P(sensors[i]);
            }
        }
        if (c.mask&Scroller) {
            auto scroller=Word(e+0x248)=teardown::Allocate('S',20);
            Vector(scroller+4,'s',c.records,44);
        }
        if (c.mask&Physics) Word(e+0x2a4)=teardown::Allocate('P',256);
        if (c.mask&Motion) Word(e+0x2a8)=P(motor);
        if (c.mask&Models) {
            Vector(e+0x2b8,'l',c.records,8);
            for (U k=0;k<c.records;++k) models.Put(Word(e+0x2bc)+k*8);
        }
        if (c.mask&Lights) Vector(e+0x278,'D',c.records,60);
        if (c.mask&Pose) pose.Put(e+0x2ac);
        if (c.mask&Mesh) mesh.Put(e+0x70);
        if (c.mask&Name) {
            spawn32::SetText(e+0x288,longName);
            Watch('N',reinterpret_cast<void*>(Word(e+0x28c)));
        }
        Check(taskcounts32::Count(0x763d10)==1);
        if (c.unwind) {
            Call(0x76cf70,{db},{id});
            Unwind(e);
        } else Call(0x75e140,{0,e});
        Check(!taskcounts32::Count(0x763d10) && Word(head)==head && !Find(id));
        Call(0x408ec0,{0,stage});
        Call(0x76ce40,{},{db});
    }
};
} // namespace teardown
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    HookJump(0xbbc8a0,reinterpret_cast<void*>(teardown::Free));
    auto rc=teardown::Run<teardown::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
