#include "command_build.h"
#include "../guardser_fixture.h"

namespace refuelser {
using namespace guardser;
using bvser32::Word;
using cmdlist32::Bind;
static U type;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    unit32::Unit unit,platform;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),v=platform.Obj(),sim=P(raw),result=0;
    Original() {
        Word(u+0x1ac)=Word(v+0x1ac)=sim;
        // The platform has already died when this task is discarded.
        Byte(u+0x18d)=Byte(v+0x18d)=1;
    }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x1073dc0,0x1073de0,0x1073e30,0xb661b0}) Call(f);
        type=bptest::Describe(0x1549158,0x3c);
        Check(Word(type+0x48)==0x6f5840 && Word(type+20)==0x6f4980 && Word(type+28)==0x6f4970);
        Call(Word(type+0x50),{},{0});
        bptest::ReleaseType(type);
    }
    static void Finish() {
        for (U f:{0x10a99e0,0x10a9980}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool read) {
        Bind(a,read,u,cmdqueue32::unitType);
        Bind(a,read,sim,cmdbuild32::simType);
        Bind(a,read,v,cmdqueue32::unitType);
        Bind(a,read,P(&result),cmdbuild32::resultType);
    }
    void Run(FILE* file,U n,bool read) {
        U storage[0x3c/4],ref[2]{};
        if (n&1) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&8?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0];
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x30) && !Word(p+0x34));
        Check(!Byte(p+0x38) && !Byte(p+0x39));
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            if (n%3==2) Call(0x6f5bf0,{P(&a),p});
            else if (n%3) Call(Word(type+28),{},{P(&a),p,0,0});
            else a.Read(type,reinterpret_cast<void*>(p));
        } else {
            Word(p+0x1c)=n&2?u:0;Word(p+0x20)=n&4?sim:0;Word(p+0x24)=n%7;
            Word(p+0x28)=n&8?P(&result):0;Word(p+0x2c)=n/3%4;
            if (n&16) Call(0x630860,{p+0x30,0,0,0,v});
            Byte(p+0x38)=bool(n&32);Byte(p+0x39)=bool(n&64);
            bvser32::Writer a(file);
            Roots(a,false);
            if (n%3==2) Call(0x6f5c90,{0,0,0,0,0,P(&a)},{p});
            else if (n%3) Call(Word(type+20),{},{P(&a),p,0,0});
            else a.Write(type,reinterpret_cast<void*>(p));
        }
        Check(Word(p+0x1c)==(n&2?u:0) && Word(p+0x20)==(n&4?sim:0));
        Check(Word(p+0x24)==n%7 && Word(p+0x28)==(n&8?P(&result):0));
        Check(Word(p+0x2c)==n/3%4 && Word(p+0x30)==(n&16?v+4:0));
        Check(Byte(p+0x38)==bool(n&32) && Byte(p+0x39)==bool(n&64));
        Word(p+0x1c)=u;Word(p+0x28)=P(&result);result=0;
        Word(u+0x318)=0x80000000;Word(u+0x31c)=2;
        Call(Word(type+(n&1?0x50:0x5c)),{},{p});
        Check(!Word(v+4) && result==1 && !Word(u+0x318) && !Word(u+0x31c));
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace refuelser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return refuelser::Cases<refuelser::Original>(argc,argv,"refuelser32.tmp");
}
