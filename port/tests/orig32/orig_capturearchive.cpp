#include "command_build.h"
#include "sim_economy.h"
#include "../capturearchive_fixture.h"

namespace capturearchive {
using bvser32::Word;
using bvser32::Lookup;
using cmdlist32::Bind;
static U types[2];
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    unit32::Unit unit,target;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),result=0;
    cmdlist32::Command cmd;
    Original() {
        Word(unit.Obj()+0x1ac)=Word(target.Obj()+0x1ac)=sim;
    }
    static void Init() {
        cmdbuild32::Register();
        simecon32::RegisterEconomy();
        for (U f:{0x10716c0,0x10716e0,0x1073d50,0x1073d70,0xb661b0}) Call(f);
        types[0]=bptest::Describe(0x1547d74,0x58);
        types[1]=bptest::Describe(0x1549084,0x70);
        // The apparent start at 6d0020 is inside the delete slot immediate.
        U funcs[26]{};
        for (U installer:{0x6d0010,0x6d0090,0x6d00a0}) {
            Call(installer,{P(funcs)});
            for (U i:{18,20,21,23}) {
                if (installer==0x6d0010 || (i==18 || i==21)==(installer==0x6d0090))
                    Check(funcs[i]==Word(types[0]+4*i));
                funcs[i]=0;
            }
        }
        Check(Word(types[0]+20)==0x6cf180 && Word(types[0]+28)==0x6cf170);
        for (U end:{0,1,2}) {
            U range[]{1,end};
            Check((Call(0x6d0000,{P(range)})&255)==(end==1));
        }
        unit32::Unit source;
        for (U t:types) {
            U storage[0x70/4]{},ref[2]{},result=0;
            Call(Word(t+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage) && ref[1]==t && !storage[7] && !storage[10]);
            storage[7]=source.Obj();
            storage[10]=P(&result);
            Call(Word(t+0x5c),{},{P(storage)});
            Call(Word(t+0x50),{},{0});
            bptest::ReleaseType(t);
        }
    }
    static void Finish() {
        for (U f:{0x10a9930,0x10a98d0,0x10a8ac0,0x10a8a60}) Call(f);
        simecon32::FinishEconomy();
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,target.Obj(),cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
    }
    U New(U type) {
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    void Delete(U type,U p) {
        Word(p+0x24)=0;
        Byte(p+(type==types[0]?0x48:0x58))=0;
        Call(Word(type+0x50),{},{p});
        Check(!Word(target.Obj()+4) && !Word(target.Entity()+4));
    }
    void Save(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        Word(p+0x1c)=unit.Obj();Word(p+0x20)=sim;Word(p+0x24)=n%5;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        Word(p+0x3c)=n&1?cmd.Addr():0;
        if (n&2) Call(0x664000,{p+0x40,target.Entity()});
        Byte(p+(k?0x58:0x48))=bool(n&4);
        if (!k) {
            Word(p+0x4c)=n-128;
            Word(p+0x50)=n+1;
            Word(p+0x54)=floats::Bits(X(n));
        } else {
            Byte(p+0x48)=bool(n&8);
            Word(p+0x4c)=floats::Bits(X(n));
            Word(p+0x50)=floats::Bits(-1);
            Word(p+0x54)=floats::Bits(3);
            if (n&16) {
                U req[6]{};
                Call(0x8a5f40,{0,0,0,0,P(req)});
                Check(req[0] && req[1]==Lookup(0x15490a8));
                Word(p+0x5c)=req[0];
                for (U i=0;i<6;++i) Word(req[0]+8+4*i)=floats::Bits(X(n+i+5));
            }
            for (U i=0;i<4;++i) Word(p+0x60+4*i)=floats::Bits(X(n+i+1));
        }
        bvser32::Writer a(file);
        Roots(a,false);
        if (Mode(n)==0) a.Write(type,reinterpret_cast<void*>(p));
        else if (Mode(n)==1) Call(Word(type+20),{},{P(&a),p,0,0});
        else {
            constexpr U direct[]{0x6d0900,0x6f3ef0};
            Call(direct[k],{P(&a)},{p});
        }
        Delete(type,p);
    }
    void Load(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        bvser32::Reader a(file);
        Roots(a,true);
        if (Mode(n)==0) a.Read(type,reinterpret_cast<void*>(p));
        else if (Mode(n)==1) Call(Word(type+28),{},{P(&a),p,0,0});
        else {
            constexpr U direct[]{0x6d0830,0x6f3d90};
            Call(direct[k],{P(&a)},{p});
        }
        Check(Word(p+0x1c)==unit.Obj() && Word(p+0x20)==sim && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==P(&result) && Word(p+0x2c)==n%4);
        Check(Word(p+0x3c)==(n&1?cmd.Addr():0));
        Check(Word(p+0x40)==(n&2?target.Entity()+4:0));
        Check(Byte(p+(k?0x58:0x48))==bool(n&4));
        if (!k) {
            Check(Word(p+0x4c)==n-128 && Word(p+0x50)==n+1 && Word(p+0x54)==floats::Bits(X(n)));
        } else {
            Check(Byte(p+0x48)==bool(n&8));
            Check(Word(p+0x4c)==floats::Bits(X(n)));
            Check(Word(p+0x50)==floats::Bits(-1));
            Check(Word(p+0x54)==floats::Bits(3));
            U req=Word(p+0x5c);
            Check(bool(req)==bool(n&16));
            if (req)
                for (U i=0;i<6;++i) Check(Word(req+8+4*i)==floats::Bits(X(n+i+5)));
            for (U i=0;i<4;++i) Check(Word(p+0x60+4*i)==floats::Bits(X(n+i+1)));
        }
        Delete(type,p);
    }
};
} // namespace capturearchive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return capturearchive::Cases<capturearchive::Original>(argc,argv,"capturearchive32.tmp");
}
