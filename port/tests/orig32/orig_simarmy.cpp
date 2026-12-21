#include "sim_army.h"
#include "../simarmy_fixture.h"

namespace simarmy {
using namespace simarmy32;
static U type;
struct Original {
    Army first,second;
    rules32::Rules rules{0x9c};
    static void Register() {
        ability32::RegisterAbility();
        army32::RegisterVariables();
        simarmy32::Register();
        Call(0xb661b0);
        type=bptest::Describe(0x153fe98,0x268);
        Check(type==0x18e2ea8 && Word(type+0x14)==0x80b5a0 && Word(type+0x1c)==0x80b590);
        Check(Call(0x63d2c0)==type);
        Call(0x80b5e0);
        for (U f:{0x80b5b0,0x811f50}) {
            Check(Call(f)==0x18e2f0c);
            Call(0xb661b0);
            Call(0x80b610);
        }
    }
    static void Finish() {
        bptest::ReleaseType(type);
        U scratch[26]{};
        Call(0xb5cb00,{0,P(scratch)});
        scratch[0]=Word(type);
        Call(0x80b4d0,{P(scratch)});
        Check(Word(scratch[11]+8)==8);
        Call(0x80b490,{0,0,0,0,P(scratch)});
        Check(!scratch[11]);
        Call(0x10afae0);
        Call(0x10afa80);
    }
    void Write(FILE* file,U i) {
        auto name=Name(i);
        first.constants[0]=i;
        first.variable.SetName(name);
        first.variable.Add(0x58,i+5);
        first.variable.words[0x110/4]=P(&rules);
        Writer w(file);
        rules.Bind(w);
        U ref[]{P(&first),type},owner[2]{};
        Call(0xb67050,{P(ref),0,0,0,0,P(&w)});
        Check(Call(0x63ccf0,{},{P(ref)})==P(&first));
        if (i%3==0) w.Write(type,&first);
        if (i%3==1) Call(0x80b5a0,{},{P(&w),P(&first),0,0});
        if (i%3==2) Call(0x8177b0,{P(&first)},{P(&w)});
        for (U p:{P(&first),0u,P(&first)})
            Check(Call(0x63cac0,{P(owner),p},{P(&w)})==P(&w));
    }
    void Read(FILE* file,U i) {
        Reader r(file);
        rules.Bind(r);
        U ref[]{P(&second),type},owner[2]{};
        Call(0xb668c0,{0,0,0,0,0,P(&r)},{P(ref)});
        if (i%3==0) r.Read(type,&second);
        if (i%3==1) Call(0x80b590,{},{P(&r),P(&second),0,0});
        if (i%3==2) Call(0x817760,{P(&second)},{P(&r)});
        for (U p:{P(&second),0u,P(&second)}) {
            U decoded=~0u;
            Check(Call(0x63ca60,{P(owner),0,0,0,P(&r),P(&decoded)})==P(&r) && decoded==p);
        }
        Check(second.constants[0]==i && second.variable.words[0x110/4]==P(&rules));
        Check(reinterpret_cast<stats32::Text*>(second.variable.words+0xec/4)->c_str()==Name(i));
        second.pad=1;
    }
};
} // namespace simarmy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<simarmy::Original>(argc>1 ? std::atoi(argv[1]):128,"simarmy32.tmp");
}
