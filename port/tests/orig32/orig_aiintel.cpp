#include "blueprint_types.h"
#include "../aiintel_fixture.h"

namespace aiintel {
using namespace bvser32;
static U type;
struct Data {
    U vtable,radar,sonar,los;
    float x,y,z;
};
static_assert(sizeof(Data)==0x1c);
struct Original : Probe {
    U brain[0xf8/4]{},sim[0x920/4+1]{},strategy[0xfc/4]{};
    U armyMethods[9]{},army[2]{P(armyMethods),P(this)};
    U reconMethods[5]{},recon[2]{P(reconMethods),P(this)};
    Data points[4]{};
    static U __thiscall GetRecon(U* self) { return P(reinterpret_cast<Original*>(self[1])->recon); }
    static U __thiscall Visibility(U* self,const float* v,U mask) {
        return reinterpret_cast<Original*>(self[1])->Query(v[0],v[1],v[2],mask);
    }
    Original() {
        armyMethods[8]=P(reinterpret_cast<void*>(GetRecon));
        reconMethods[4]=P(reinterpret_cast<void*>(Visibility));
        brain[0x34/4]=P(army);
        brain[0xcc/4]=P(sim);
        strategy[0x4c/4]=P(brain);
    }
    static void Register() {
        Redirect();
        for (U f:{0xb5d550,0xb5e800,0x1066fe0,0x1067000,0x95f4c0,0x95f4f0,0x9686f0,0x95f520,
                  0x1085580,0x10855a0,0xb661b0}) Call(f);
        type=bptest::Describe(0x1567480,28);
        Require(type==Call(0x95e3e0) && Call(0x95e3e0)==type);
        Require(Word(type+0x1c)==0x95f490 && Word(type+0x14)==0x95f4a0);
        bptest::ReleaseType(type);
        U scratch[27]{};
        Call(0xb5cb00,{0,P(scratch)});
        Call(0x95f440,{0,0,0,0,P(scratch)});
        Require(scratch[0]==0x131f4a4);
    }
    static void Finish() { Call(0x10b8b10); Call(0x10b8ab0); }
    void Init(Trial test) {
        t=test;
        count=0;
        sim[0x920/4]=test.Tick();
        strategy[0x94/4]=P(points);
        strategy[0x98/4]=P(points+test.Count());
        strategy[0x9c/4]=P(points+4);
    }
    void Refresh(U j,Trial test) {
        auto& p=points[j];
        Call(0x95f2b0,{P(&p)});
        Require(!p.radar && !p.sonar && !p.los);
        bptest::CheckObject(P(&p),type);
        p.x=test.X(j); p.y=42.f; p.z=test.Z(j);
        p.radar=test.Start(j); p.sonar=test.i; p.los=test.Start(j)-1;
        Call(0x95f2d0,{0,0,0,0,P(brain)},{P(&p)});
    }
    bool Need(U age) { return Call(0x965bb0,{0,P(strategy)},{age})&255; }
    void Write(FILE* f) {
        Writer a(f);
        for (U j=0;j<t.Count();++j) a.Write(type,&points[j]);
    }
    void Restore(FILE* f) {
        Reader a(f);
        for (U j=0;j<t.Count();++j) {
            auto& p=points[j];
            Data old=p;
            p={};
            Call(0x95f2b0,{P(&p)});
            a.Read(type,&p);
            Require(!std::memcmp(&p,&old,sizeof(p)));
        }
    }
};
} // namespace aiintel
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return aiintel::Cases<aiintel::Original>(argc>1 ? std::atoi(argv[1]):512,"aiintel32.tmp");
}
