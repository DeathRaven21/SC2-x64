#include "bvser.h"
#include "engine_stats.h"
#include "../effectmanager_fixture.h"

namespace emgr {
using bvser32::Word;
static U sim[0xb70/4],rules[20],vt=P(rules),entity[16],stat[16],bp[16],slots[18];
static U manager,count;
static U __thiscall Find(U self,const stats32::Text* text) {
    Require(self==P(&vt));
    auto mask=Lookup(text->c_str());
    Word(P(bp)+0x24)=((mask&4)>>2)|((mask&2)<<7)|((mask&1)<<16);
    return mask==8?0:P(bp);
}
static U __thiscall Construct(int army,U item,U owner,const U* p,U blueprint,bool flag) {
    Require(owner==manager && blueprint==P(bp) && !p[0] && !p[1] && !p[2]);
    Creation(++count,army,flag);
    Word(item)=P(slots);
    Word(item+4)=count;
    Word(item+0x34)=Word(item+0x38)=item+0x34;
    return item;
}
static void __thiscall Release(U item,U flags) {
    Require(flags==1);
    Removed(Word(item+4));
    Call(0x74e3c0,{item+0x34});
    Call(0xbbc8a0,{},{item});
}
static void __thiscall On(U item,U who) {
    Require(who==P(entity));
    Placement('o',Word(item+4),0);
}
extern "C" __attribute__((used)) void __cdecl At(U item,U who) {
    Require(who==P(entity));
    Placement('e',Word(item+4),0);
}
__attribute__((naked)) static void AtThunk() {
    asm volatile("pushl %eax\n\tpushl %esi\n\tcall _At\n\taddl $8,%esp\n\tret");
}
static void __thiscall Attach(U item,U who,int bone) {
    Require(who==P(entity));
    Placement('a',Word(item+4),bone);
}
extern "C" __attribute__((used)) void __cdecl Detached(U item,U who,int bone) {
    Require(who==P(entity));
    Placement('d',Word(item+4),bone);
}
extern "C" __attribute__((used)) void __cdecl Positioned(U item,const float* p,const float* d) {
    Require(p[0]==2 && p[2]==5 && d[0]==3 && d[1]==4);
    Placement('p',Word(item+4),int(p[1]));
}
__attribute__((naked)) static void DetachThunk() {
    asm volatile("pushl %ecx\n\tpushl %esi\n\tpushl %edi\n\tcall _Detached\n\taddl $12,%esp\n\tret");
}
__attribute__((naked)) static void PositionThunk() {
    asm volatile("pushl %eax\n\tpushl 8(%esp)\n\tpushl %edi\n\tcall _Positioned\n\taddl $12,%esp\n\tret $4");
}
static void __thiscall Update(U item) {
    ++stat[9];
    if (Advance(Word(item+4))) Call(0x74e1c0,{0,manager},{item});
}
struct Driver {
    explicit Driver(U fidelity) {
        count=0;
        Word(0x15277f8)=fidelity;
        manager=Call(0x74e200,{},{P(sim)});
        Require(Call(0x74e1b0,{0,manager})==P(sim));
    }
    void* Add(U kind,int bone,const char* name,int army,bool flag) {
        float p[]{2,float(bone),5},d[]{3,4,0};
        if (kind>2) return reinterpret_cast<void*>(Call(kind==3?0x740010:0x7401c0,
            {0,manager},{P(entity),P(name),U(army),U(flag)}));
        U entry=!kind?0x73fb10:kind==1?0x73fe60:0x73fcc0;
        return reinterpret_cast<void*>(Call(entry,{0,manager},
            {kind==2?P(p):P(entity),kind==2?P(d):U(bone),P(name),U(army),U(flag)}));
    }
    void Expire(void* item) { Call(0x74e1c0,{0,manager},{P(item)}); }
    void Collect() { Call(0x74e500,{0,manager}); }
    void Step() {
        stat[9]=123;
        Call(0x74e480,{0,manager});
        std::printf(" =%u",stat[9]);
    }
    ~Driver() { Call(0x74e390,{0,manager},{1}); }
};
void Redirect() {
    bvser32::Redirect();
    Word(P(sim)+0x8cc)=P(&vt);
    rules[19]=P(reinterpret_cast<void*>(Find));
    Word(0x18f8ec8)=P(stat);
    slots[2]=P(reinterpret_cast<void*>(Release));
    slots[15]=P(reinterpret_cast<void*>(On));
    slots[16]=P(reinterpret_cast<void*>(Attach));
    slots[17]=P(reinterpret_cast<void*>(Update));
    HookJump(0x73d2b0,reinterpret_cast<void*>(Construct));
    HookJump(0x73a930,reinterpret_cast<void*>(AtThunk));
    HookJump(0x73a9c0,reinterpret_cast<void*>(DetachThunk));
    HookJump(0x73a860,reinterpret_cast<void*>(PositionThunk));
}
} // namespace emgr

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    emgr::Redirect();
    return emgr::Run<emgr::Driver>(argc>1?std::atoi(argv[1]):256);
}
