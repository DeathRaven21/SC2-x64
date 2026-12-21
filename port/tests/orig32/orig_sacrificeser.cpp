#include "command_build.h"
#include "../guardser_fixture.h"

namespace sacrificeser {
using namespace guardser;
using bvser32::Word;
using cmdlist32::Bind;
static U type;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    unit32::Unit unit,target;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),v=target.Obj(),sim=P(raw),result=0;
    cmdlist32::Command cmd;
    Original() { Word(u+0x1ac)=Word(v+0x1ac)=sim; }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x10740d0,0x10740f0,0xb661b0}) Call(f);
        type=bptest::Describe(0x1549230,0x58);
        Check(Word(type+0x48)==0x6f6de0 && Word(type+20)==0x6f60d0 && Word(type+28)==0x6f60c0);
        Call(Word(type+0x50),{},{0});
        bptest::ReleaseType(type);
    }
    static void Finish() {
        for (U f:{0x10a9a90,0x10a9a30}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool read) {
        Bind(a,read,u,cmdqueue32::unitType);
        Bind(a,read,sim,cmdbuild32::simType);
        Bind(a,read,v,cmdqueue32::unitType);
        Bind(a,read,cmd.Addr(),cmdlist32::command);
        Bind(a,read,P(&result),cmdbuild32::resultType);
    }
    void Run(FILE* file,U n,bool read) {
        U storage[0x58/4],ref[2]{};
        if (n&1) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&8?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0];
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x3c) && !Word(p+0x40));
        Check(!Byte(p+0x48) && !Word(p+0x4c) && Word(p+0x50)==1 && Word(p+0x54)==floats::Bits(10));
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            if (n%3==2) Call(0x6f71d0,{P(&a)},{p});
            else if (n%3) Call(Word(type+28),{},{P(&a),p,0,0});
            else a.Read(type,reinterpret_cast<void*>(p));
        } else {
            Word(p+0x1c)=n&2?u:0;Word(p+0x20)=n&4?sim:0;Word(p+0x24)=n%7;
            Word(p+0x28)=n&8?P(&result):0;Word(p+0x2c)=n/3%4;
            Word(p+0x3c)=n&16?cmd.Addr():0;
            if (n&32) Call(0x664000,{p+0x40,target.Entity()});
            Byte(p+0x48)=bool(n&64);
            Word(p+0x4c)=n-128;Word(p+0x50)=n+1;Word(p+0x54)=floats::Bits(X(n));
            bvser32::Writer a(file);
            Roots(a,false);
            if (n%3==2) Call(0x6f72a0,{P(&a)},{p});
            else if (n%3) Call(Word(type+20),{},{P(&a),p,0,0});
            else a.Write(type,reinterpret_cast<void*>(p));
        }
        Check(Word(p+0x1c)==(n&2?u:0) && Word(p+0x20)==(n&4?sim:0));
        Check(Word(p+0x24)==n%7 && Word(p+0x28)==(n&8?P(&result):0));
        Check(Word(p+0x2c)==n/3%4);
        Check(Word(p+0x3c)==(n&16?cmd.Addr():0) && Word(p+0x40)==(n&32?v+12:0));
        Check(Byte(p+0x48)==bool(n&64));
        Check(Word(p+0x4c)==n-128 && Word(p+0x50)==n+1 && Word(p+0x54)==floats::Bits(X(n)));
        Word(p+0x1c)=u;Word(p+0x28)=P(&result);result=0;
        Word(p+0x24)=0;Byte(p+0x48)=0;
        Call(Word(type+(n&1?0x50:0x5c)),{},{p});
        Check(!Word(v+12) && result==2);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace sacrificeser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return sacrificeser::Cases<sacrificeser::Original>(argc,argv,"sacrificeser32.tmp");
}
