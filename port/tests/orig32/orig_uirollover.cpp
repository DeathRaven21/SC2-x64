#include "blueprint.h"
#include "statvalues.h"
#include "taskcounts.h"
#include "../uirollover_fixture.h"

namespace uirollover {
using bvser32::Word;
struct Original {
    script32::State vm;
    U view[0x560/4]{},units[4][0x720/4]{},armies[3][0x164/4]{},blueprints[4][0x7b8/4]{};
    stats32::Stats stats[3]{};
    U* index=view+0x5c/4;
    static void Text(U* at,const char* str) {
        auto& t=*reinterpret_cast<stats32::Text*>(at);
        t.size=std::strlen(str);
        if (t.size<16) {
            std::memcpy(t.small,str,t.size+1);
            t.capacity=15;
        } else {
            t.heap=const_cast<char*>(str);
            t.capacity=t.size;
        }
    }
    void Add(U id,U* unit) {
        U entry[]{id,P(unit)},out[2]{};
        Check(Call(0xa8f990,{P(index)},{P(out),P(entry)})==P(out));
        Check((out[1]&255) && Word(out[0]+12)==id);
    }
    Original() {
        Word(0x18ca63c)=P(view);
        Call(0xa8f910,{0,0,0,0,P(index)});
        Add(buildId,units[1]);
        Add(guardId,units[2]);
        Add(propId,units[3]);
        for (U f:{0x1066560,0x108b2f0}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        blueprint32::Run(vm,setup);
        for (U k=0;k<4;++k) {
            auto* p=units[k];
            auto* bp=blueprints[k];
            bp[0]=0x135aef0;
            Text(bp+2,bpNames[k]);
            if (k==3) {
                p[0]=0x139f18c;
                p[0xac/4]=Bits(.375f);
                break;
            }
            p[0]=0x13a094c;
            p[0x1c0/4]=0x13a09e4;
            p[0x180/4]=P(armies[k]);
            armies[k][0]=11+k;
            Check(Call(0x40b650,{0,0,0,0,P(stats+k)})==P(stats+k));
            p[0x200/4]=P(stats+k);
            blueprint32::Get(P(vm.wrapper),p+0x1e8/4,objectNames[k]);
        }
    }
    ~Original() {
        for (U k=0;k<3;++k) {
            blueprint32::Release(units[k]+0x1e8/4);
            Call(0x40b880,{0,0,0,0,P(stats+k)});
        }
        Call(0xa8f940,{P(index)});
        Word(0x18ca63c)=0;
    }
    std::string Run(Trial t) {
        for (U k=0;k<4;++k) {
            auto* p=units[k];
            p[0x1ac/4]=t.HasBP(k)?P(blueprints[k]):0;
            if (k==3) break;
            blueprints[k][0x7b4/4]=t.Motion(k);
            p[0x1a8/4]=t.Id(k);
            p[0x698/4]=t.Flags(k);
            p[0x248/4]=t.Upgrade()?64:0;
            p[0x64/4]=Bits(t.Value(k,0));
            p[0x68/4]=Bits(t.Value(k,1));
            armies[k][0x160/4]=t.Color(k);
            for (U n=0;n<4;++n) p[0x254/4+n]=Bits(t.Value(k,n+2));
            for (U n=0;n<9;++n) {
                p[0x264/4+n]=U(t.Count(k,n));
                p[0x2d8/4+n]=Bits(t.Value(k,n+6));
            }
            for (U n=0;n<3;++n) p[0x2fc/4+n]=t.TargetId(n);
            Text(p+0x2a0/4,t.Name(k));
            auto* kills=stats32::Lookup(stats[k],"KILLS");
            kills->mType=2;
            stats32::SetInt(*kills,t.Count(k,10));
        }
        view[0x50c/4]=t.Valid();
        view[0x51c/4]=t.Target()<4?P(units[t.Target()]+2):0;
        blueprint32::Run(vm,script);
        for (auto& p:units) Check(!p[2]);
        return blueprint32::Result(vm);
    }
};
} // namespace uirollover
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    stats32::PrepareValues(true);
    return uirollover::Cases<uirollover::Original>(argc,argv);
}
