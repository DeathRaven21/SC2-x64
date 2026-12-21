#include "squad_archive.h"

namespace squadser {
using namespace bvser32;
static U type;
struct Squad {
    U words[0x60/4]{};
    U p=P(words);
    Squad() { Call(0x83fe70,{},{p}); }
    ~Squad() { Call(0x83ffd0,{0,0,0,0,p}); }
};
struct Original {
    squad32::References refs;
    static void Register() {
        squad32::Register();
        type=bptest::Describe(0x155abd8,0x60);
        Require(Call(0x849be0)==type);
        Require(Call(0x849570,{0,0x18e3e3c})==type && Call(0x8495d0,{0,0x18e3e50})==type);
        for (U f:{0x840bc0,0x84a080}) {
            U result[6]{},ref[2]{};
            Call(f,{0,0,0,0,P(result)},{0,0,0,P(result)});
            Require(result[0] && result[1]==type && result[4]==1);
            Call(0x84a090,{result[0],0,0,0,P(ref)});
            Require(ref[0]==result[0] && ref[1]==type && Call(0x84a7c0,{},{P(ref)})==result[0]);
            if (f==0x840bc0) Call(0x84a060,{},{result[0]});
            else Call(0x841490,{result[0]});
        }
    }
    static void Finish() { squad32::Finish(); }
    void Write(FILE* file,U i) {
        Sample d{i};
        squad32::Platoon platoon;
        Squad extra;
        refs.Populate(platoon.p,d);
        refs.Fill(extra.p,d,15);
        Writer w(file);
        refs.Bind(P(&w),false);
        U owner[2]{},kind=d.Class(15);
        if (i&1) Call(0x84b3d0,{0,0,0,0,0,P(&w)},{P(&kind),P(owner)});
        else Call(0x84b780,{},{P(&w),P(&kind),P(owner)});
        if (i%3==0) w.Write(type,extra.words);
        else if (i%3==1) Call(0x84a0d0,{extra.p},{P(&w)});
        else Call(0x840c60,{},{P(&w),extra.p,0,0});
        if (i&1) Call(0x8492c0,{P(&w)},{platoon.p});
        else {
            U base=Word(platoon.p+0x38),nil=0;
            for (U k=0;k<d.Count();++k)
                Require(Call(0x84a2a0,{P(owner),Word(base+k*4)},{P(&w)})==P(&w));
            Require(Call(0x84a2d0,{P(&nil),P(owner)},{P(&w)})==P(&w));
        }
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        squad32::Platoon platoon;
        Squad extra;
        Reader r(file);
        refs.Bind(P(&r),true);
        U owner[2]{},kind=~0u;
        if (i&1) Call(0x84b390,{P(&r)},{P(&kind),P(owner)});
        else Call(0x84b750,{0,0,0,0,P(&r)},{P(&kind),P(owner)});
        Require(kind==d.Class(15));
        if (i%3==0) r.Read(type,extra.words);
        else if (i%3==1) Call(0x84a0c0,{extra.p},{P(&r)});
        else Call(0x840c50,{},{P(&r),extra.p,0,0});
        refs.Check(extra.p,d,15);
        if (i&1) Call(0x8491d0,{},{platoon.p,P(&r)});
        else {
            for (U k=0;k<=d.Count();++k) {
                U s=0;
                Require(Call(0x84a230,{P(owner),0,0,0,0,P(&r)},{P(&s)})==P(&r));
                if (k==d.Count()) { Require(!s); break; }
                Require(s!=0);
                Call(0x849890,{platoon.p+0x38},{Word(platoon.p+0x3c),P(&s),P(&s)+4});
            }
        }
        refs.Verify(platoon.p,d);
    }
};
} // namespace squadser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<squadser::Original>(argc>1 ? std::atoi(argv[1]):512,"squadser32.tmp");
}
