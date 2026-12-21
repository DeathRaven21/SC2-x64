#include "sti_unit_variable.h"

namespace unitvar {
using namespace unit32;

struct Original : VariableSetup {
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        Bind(a);
        attrs.Bind(a);
        Variable v{},dest{};
        v.Init();
        dest.Init();
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            FillVariable(v,i);
            Variable copy{};
            copy.Copy(v);
            VerifyVariable(copy,i,false);
            dest.Assign(v);
            VerifyVariable(dest,i,false);
            copy.Destroy();
            U w=P(&a);
            switch (i%5) {
            case 0: a.Write(type,&v); break;
            case 1: Call(0x615a80,{},{w,P(&v),0,0}); break;
            case 2: Call(0x618840,{w},{P(&v)}); break;
            case 3: Check(Call(0x68abc0,{0,0,0,0,0,w},{P(&v),0})==w); break;
            default: Call(0x68b120,{},{w,P(&v),0});
            }
            U fields[]{P(&v.data.job),P(&v.economy[0]),P(&v.data.movement),P(&v.data.path)};
            constexpr U writes[]{0x619c90,0x619cd0,0x619de0,0x619e20};
            constexpr U direct[]{0x61a600,0x61a670,0x61a7f0,0x61a860};
            for (U j=0;j<4;++j) {
                if (i%2) Check(Call(writes[j],{0,0,0,0,0,w},{fields[j],0})==w);
                else Call(direct[j],{},{w,fields[j],0});
            }
            Check(Call(0x619dc0,{P(&v.data.wide),0,0,0,w})==w);
            U pose=P(v.poses);
            if (i%3==2) Call(0x61a6c0,{pose,0,0,0,0,w});
            else Check(Call(i%3 ? 0x619d10:0x61aef0,{pose},{w})==w);
        }
        dest.Destroy();
        v.Destroy();
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Bind(a);
        attrs.Bind(a);
        Variable v{},dest{};
        v.Init();
        dest.Init();
        PoseRef extra{};
        v.Local(13);
        v.data.flags[4]=false;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            U r=P(&a);
            switch (i%5) {
            case 0: a.Read(type,&v); break;
            case 1: Call(0x615a60,{},{r,P(&v),0,0}); break;
            case 2: Call(0x618030,{0,0,0,0,0,r},{P(&v)}); break;
            case 3: Check(Call(0x68aac0,{r},{P(&v),0})==r); break;
            default: Call(0x68b0f0,{0,0,0,0,r},{P(&v),0});
            }
            VerifyVariable(v,i,true);
            Variable copy{};
            copy.Copy(v);
            dest.Assign(v);
            VerifyVariable(copy,i,true);
            VerifyVariable(dest,i,true);
            copy.Destroy();

            int job=0,move=0,path=0;
            std::array<float,3> amount{};
            U fields[]{P(&job),P(&amount),P(&move),P(&path)};
            constexpr U reads[]{0x619a70,0x619ab0,0x619b90,0x619bd0};
            constexpr U direct[]{0x61a5d0,0x61a640,0x61a7c0,0x61a830};
            for (U j=0;j<4;++j) {
                if (i%2) Check(Call(reads[j],{r},{fields[j],0})==r);
                else Call(direct[j],{0,0,0,0,r},{fields[j],0});
            }
            Check(job==v.data.job && move==v.data.movement && path==v.data.path && amount==v.economy[0]);
            long long wide=0;
            Check(Call(0x619b80,{0,P(&wide),0,0,r})==r && wide==v.data.wide);
            if (i&1) Check(Call(0x619af0,{0,P(&extra),0,0,r})==r);
            else Call(0x61a6b0,{0,P(&extra)},{r});
            Check(extra.object==v.poses[0].object && extra.control==v.poses[0].control);
            PoseRef assigned{};
            for (int n=0;n<2;++n)
                Check(Call(0x61b4e0,{P(&extra),0,0,0,P(&assigned)})==P(&assigned));
            VerifyPose(assigned,PoseId(i,0),true);
            Call(0x61b4a0,{P(&assigned)});
        }
        Call(0x61afc0,{P(&extra)});
        dest.Destroy();
        v.Destroy();
    }
};
} // namespace unitvar

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<unitvar::Original>(argc>1 ? std::atoi(argv[1]) : 128,"stiunitvariable32.tmp");
}
