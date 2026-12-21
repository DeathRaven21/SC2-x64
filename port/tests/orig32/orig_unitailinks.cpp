#include "unit_ai_links.h"
#include "unit_runtime.h"
#include "taskcounts.h"
#include "../unitailinks_fixture.h"

namespace unitailinks {
using namespace bvser32;
struct Original {
    unit32::Unit unit;
    U types[3]{};
    U base[49]{},item[25]{},platoons[2][84]{{0x137ec80},{0x137ec80}};
    U objects[3][3]{};
    Original() {
        Redirect();
        taskcounts32::Prepare();
        for (U f:{0xb5ec70,0xb5edb0,0x1066240,0x4fbff0}) Call(f);
        unit32::RegisterAiLinks();
        Call(0xb661b0);
        U a=types[0]=bptest::Describe(0x1551c98,196);
        U b=types[1]=bptest::Describe(0x1551c74,100);
        types[2]=Lookup(0x154199c);
        Check(types[2] && Call(0x7a2ca0)==a && Call(0x91d080)==a && Call(0x7a2c80)==b && Call(0x9476e0)==b);
        for (U j=0;j<2;++j) {
            U t=types[j],raw[26]{};
            bptest::ReleaseType(t);
            Call(0xb5cb00,{0,P(raw)});
            Call(j?0x948190:0x9200b0,{P(raw)});
            Check(raw[18]==Word(t+0x48));
            Call(j?0x948150:0x920070,{0,0,0,0,P(raw)});
            Check(raw[0]==0x131f4a4);
            U ref[2]{};
            Call(Word(t+0x48),{},{P(ref)});
            objects[j][1]=ref[0];
            Check(ref[0] && ref[1]==t);
            U place=j?P(item):P(base);
            Call(Word(t+0x54),{},{P(ref),place});
            Check(ref[0]==place && ref[1]==t);
            objects[j][2]=place;
            for (U k=1;k<=2;++k) {
                U p=objects[j][k];
                bptest::CheckObject(p,t);
                // 0x91d580 leaves the four owned managers for a subsequent load.
                // Supply null managers for this isolated external owner.
                if (!j) for (U n=0x38;n<=0x44;n+=4) Word(p+n)=0;
                if (j) Check(!Word(p+4) && (Word(p+0x44)&0xffff)==1 && !Word(p+0x5c));
            }
        }
        objects[2][1]=P(platoons[0]);
        objects[2][2]=P(platoons[1]);
    }
    ~Original() {
        for (U j=0;j<2;++j) {
            Call(Word(types[j]+0x5c),{},{objects[j][2]});
            Call(Word(types[j]+0x50),{},{objects[j][1]});
        }
        unit32::FinishAiLinks();
    }
    void Register(U a,bool reading) {
        for (U j=0;j<3;++j) for (U k=1;k<=2;++k) {
            U ref[]{objects[j][k],types[j]};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
            Check(Call(0x7ae6b0,{},{P(ref)})==(j==0?ref[0]:0));
            Check(Call(0x7ae8a0,{},{P(ref)})==(j==1?ref[0]:0));
        }
    }
    void Save(FILE* file,U i) {
        Writer w(file);
        U a=P(&w),p=unit.Obj()+0x880,owner[2]{},f[]{0x7ad550,0x7ad5e0,0x7ad680};
        Register(a,false);
        for (U j=0;j<3;++j) {
            Word(p+4*j)=objects[j][Index(i,j)];
            if (j==2 && i%3==1) Check(Call(0x7ac390,{p+4*j,P(owner)},{a})==a);
            else if (j==2 && i%3==2) Call(0x7acba0,{p+4*j,P(owner),0,0,0,a});
            else Check(Call(f[j],{P(owner),Word(p+4*j)},{a})==a);
        }
    }
    void Load(FILE* file,U i) {
        Reader r(file);
        U a=P(&r),p=unit.Obj()+0x880,owner[2]{},f[]{0x7ad4f0,0x7ad580,0x7ad610};
        Register(a,true);
        for (U j=0;j<3;++j) {
            Word(p+4*j)=1;
            if (i&1) Check(Call(0x7abf50+16*j,{P(owner),a,0,0,0,p+4*j})==a);
            else Check(Call(f[j],{P(owner),0,0,0,a,p+4*j})==a);
            Check(Word(p+4*j)==objects[j][Index(i,j)]);
        }
    }
};
} // namespace unitailinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<unitailinks::Original>(argc>1?std::atoi(argv[1]):270);
}
