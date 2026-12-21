#include "command_build.h"
#include "../cmdbuild_fixture.h"

namespace cmdbuild {
using namespace cmdbuild32;
using cmdlist32::Bind;
using bvser32::Writer;
using bvser32::Reader;

struct Original {
    unit32::Unit unit;
    unit32::Entity attached;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),u=unit.Obj();
    cmdqueue32::Queue normal{u},alternate{u};
    cmdlist32::Immediate immediate{u};
    int output=0;
    Original() {
        Word(u+0x1ac)=sim;
        Word(u+0x75c)=P(&normal);
        Word(u+0x760)=P(&alternate);
        Word(u+0x764)=P(&immediate);
        Call(0x408d00,{sim+0x980});
    }
    ~Original() { Call(0x408d40,{},{sim+0x980}); }
    static void Init() {
        cmdbuild32::Register();
        bptest::Describe(0x153e6b4,0x30);
        bptest::Describe(0x15483d0,0x30);
        U obj[12]{},ref[2]{};
        Check(Call(0x6d8260,{},{P(ref),P(obj)})==P(ref));
        Check(ref[0]==P(obj) && ref[1]==built && obj[0]==0x136986c);
        Call(0x6d82c0,{},{P(obj)});
        Call(0x6d8240,{},{0});
        bptest::ReleaseType(built);
    }
    static void Finish() {
        cmdbuild32::Finish();
        Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x409ab0));
    }
    void RunBuild(U n) {
        U a=Call(0x653480,{},{u,n%2?P(&alternate):0});
        U b=Call(0x653500,{},{u});
        U parent=a-0x30;
        Check(Word(a)==0x1364a1c && Word(b)==0x1364abc);
        Check(Word(parent+0x44)==P(n%2?&alternate:&normal));
        U t=Word(parent+12),child=Word(t+16);
        Check(Word(child)==0x136986c && Word(child+0x28)==parent+0x2c);
        auto execute=[&] {
            auto ret=Call(0x6d5e50,{0,child});
            State(int(ret),int(Word(child+0x24)));
        };
        Word(u+0x758)=n%3?P(&normal):0;
        Check((Call(0x7947d0,{0,u})&255)==bool(n%3));
        Word(u+0x1f4)=n%5?attached.Obj()+4:0;
        Word(u+0x18c)=1;
        execute();
        Word(u+0x18c)=0;
        execute();
        Word(u+0x758)=0;
        execute();
        Word(u+0x1f4)=0;
        execute();
        Word(child+0x24)=2;
        execute();
        Call(0x408ec0,{0,sim+0x980});
        Check(Word(t+16)==parent && (Word(t+24)&255));
        Call(0x657420,{0,a},{1});
        Call(0x657410,{0,b},{1});
        Call(0x408ec0,{0,sim+0x980});
        Check(Word(sim+0x980)==sim+0x980 && Word(sim+0x988)==sim+0x988);
    }
    template<class Archive> void BindRoots(Archive& a,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,simType);
        Bind(a,reading,P(&output),resultType);
    }
    void Save(FILE* f,U n) {
        U p=NewChild();
        Word(p+0x1c)=n&1?u:0;
        Word(p+0x20)=n&2?sim:0;
        Word(p+0x24)=n%3;
        Word(p+0x28)=n%3==2 ? P(&output):n%3==1 ? p+0x2c:0;
        Word(p+0x2c)=U(Result(n));
        Writer w(f);
        BindRoots(w,false);
        if (n%4==0) w.Write(built,reinterpret_cast<void*>(p));
        else if (n%4==1) Call(0x6d60c0,{},{P(&w),p,0,0});
        else if (n%4==2) Call(0x6d9640,{},{p,P(&w)});
        else Call(0x6d3bc0,{},{P(&w),p,0,0});
        Call(0x6d8240,{},{p});
    }
    void Load(FILE* f,U n) {
        U p=NewChild();
        Reader r(f);
        BindRoots(r,true);
        if (n%4==0) r.Read(built,reinterpret_cast<void*>(p));
        else if (n%4==1) Call(0x6d6070,{},{P(&r),p,0,0});
        else if (n%4==2) Call(0x6d9600,{0,0,0,0,P(&r)},{p});
        else Call(0x6d3bb0,{},{P(&r),p,0,0});
        Check(Word(p+0x1c)==(n&1?u:0) && Word(p+0x20)==(n&2?sim:0));
        Check(Word(p+0x24)==n%3 && Word(p+0x2c)==U(Result(n)));
        Check(Word(p+0x28)==(n%3==2 ? P(&output):n%3==1 ? p+0x2c:0));
        Call(0x6d8240,{},{p});
    }
};
} // namespace cmdbuild

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdbuild::Cases<cmdbuild::Original>(argc>1?std::atoi(argv[1]):256,"cmdbuild32.tmp");
}
