#include "army_archive.h"
#include "../armylist_fixture.h"

namespace armylist {
using namespace bvser32;
struct Original {
    U sim[0x980/4]{0x1381b24};
    static void Register() {
        armyserde32::Register();
        bptest::Describe(0x1558c08,0x320);
    }
    static void Finish() { armyserde32::Finish(); }
    void Write(FILE* file,const Sample& s) {
        armyserde32::Army armies[8];
        U slots[8]{};
        for (U i=0;i<s.Count();++i) {
            auto p=armies[i].p;
            Word(p+0x268)=P(sim);
            Word(p+8)=s.Index(i);
            slots[i]=s.Empty(i)?0:p;
        }
        Word(P(sim)+0x938)=P(slots);
        Word(P(sim)+0x93c)=P(slots)+4*s.Count();
        Writer a(file);
        U r[]{P(sim),Lookup(0x153feb4)},owner[2]{};
        Call(0xb67050,{P(r),0,0,0,0,P(&a)});
        if (s.Forward()) Call(0x63cac0,{P(owner),slots[s.Pick()]},{P(&a)});
        Call(0x877a00,{P(&a),0,0,0,P(sim)});
        Call(0x63cac0,{P(owner),slots[s.Pick()]},{P(&a)});
    }
    void Read(FILE* file,const Sample& s) {
        U v=P(sim)+0x934;
        if (s.Prior()) {
            auto first=Call(0xefe00e,{},{4*s.Prior()});
            std::memset(reinterpret_cast<void*>(first),0,4*s.Prior());
            Word(v+4)=first;
            Word(v+8)=Word(v+12)=first+4*s.Prior();
        }
        U early=0,late=0;
        {
            Reader a(file);
            U r[]{P(sim),Lookup(0x153feb4)},owner[2]{};
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(r)});
            if (s.Forward()) Call(0x63ca60,{P(owner),0,0,0,P(&a),P(&early)});
            Call(0x877a90,{P(&a)},{P(sim)});
            Call(0x63ca60,{P(owner),0,0,0,P(&a),P(&late)});
        }
        auto first=Word(v+4);
        Require(Word(v+8)-first==4*s.Count());
        U expected=s.Count()?Word(first+4*s.Pick()):0;
        Require(expected==late && (!s.Forward() || expected==early));
        for (U i=0;i<s.Count();++i) {
            U p=Word(first+4*i);
            if (s.Empty(i)) Require(!p);
            else {
                Require(p && Word(p+0x268)==P(sim) && Word(p+8)==s.Index(i));
                Call(0x816180,{},{p});
                Call(0xefe003,{},{p});
            }
        }
        if (first) Call(0xefe003,{},{first});
    }
};
} // namespace armylist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return armylist::Run<armylist::Original>(argc,argv);
}
