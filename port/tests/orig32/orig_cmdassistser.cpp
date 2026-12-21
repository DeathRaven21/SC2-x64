#include "command_build.h"
#include "../cmdassistser_fixture.h"

namespace cmdassistser {
using bvser32::Word;
using cmdlist32::Bind;
static U type;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Transport {
    U* vt;
    static U __thiscall Cargo(Transport*,U dst,bool all) {
        Check(all);
        Word(dst)=Word(dst+4)=dst;
        Word(dst+8)=Word(dst+12)=Word(dst+20)=dst+24;Word(dst+16)=dst+40;
        return dst;
    }
    static void __thiscall Prune(Transport*) {}
    Transport() {
        static U table[37]{};
        table[4]=P(reinterpret_cast<void*>(Cargo));table[36]=P(reinterpret_cast<void*>(Prune));vt=table;
    }
};

struct Original {
    unit32::Unit unit;
    Transport transport;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),sim=P(raw);
    U parent=cmdbuild32::NewChild(),result=0;
    Original() { Word(u+0x1ac)=sim;Word(u+0x864)=P(&transport); }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0xb6fe20,0xb703a0,0x1067e10,0x1067e30,0x1067f30,0x1067f50,
                  0x6ba8a0,0x6ba8d0,0x6bb790,0x6ba900,0x10706e0,0x1070700,0xb661b0}) Call(f);
        type=bptest::Describe(0x1547280,0x68);
        Check(Call(0x6bb810)==type && Word(type+20)==0x6ba890 && Word(type+28)==0x6ba880);
        U funcs[26]{};
        Call(0x6bb770,{P(funcs)});
        for (U j:{18,20,21,23}) Check(funcs[j]==Word(type+j*4));
        funcs[18]=funcs[20]=funcs[21]=funcs[23]=0;
        Call(0x6bb7f0,{P(funcs)});Call(0x6bb800,{P(funcs)});
        for (U j:{18,20,21,23}) Check(funcs[j]==Word(type+j*4));
        unit32::Unit unit;
        Transport transport;
        Word(unit.Obj()+0x864)=P(&transport);
        U ref[2]{},buf[0x68/4]{};
        Call(Word(type+0x54),{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==type && !buf[7] && !buf[12]);
        buf[7]=unit.Obj();
        U copy[2]{};
        Call(0x6bba40,{P(buf),0,0,0,P(copy)});
        Check(copy[0]==ref[0] && copy[1]==type);
        Call(Word(type+0x5c),{},{P(buf)});Call(Word(type+0x50),{},{0});
        bptest::ReleaseType(type);
    }
    static void Finish() {
        for (U f:{0x6ba830,0x6ba7d0}) {
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});tmp[0]=Word(type);
            Call(0x6ba870,{P(tmp)});
            Check(tmp[12]-tmp[11]==20 && Word(tmp[11]+4)==cmdbuild32::taskType);
            Call(f,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        for (U f:{0x10a8210,0x10a81b0,0x109d490,0x109d430,0x109d2e0,0x109d2d0}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
    }
    U New() {
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    void Save(FILE* file,U n) {
        U p=New();
        Word(p+0x1c)=u;Word(p+0x20)=sim;Word(p+0x24)=n%5;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        Word(p+0x30)=n&1?parent:0;
        for (U i=0;i<9;++i) Word(p+0x34+i*4)=Cell(n,i);
        Word(p+0x58)=floats::Bits(X(n));Word(p+0x5c)=floats::Bits(-1);Word(p+0x60)=floats::Bits(Y(n));
        Byte(p+0x64)=bool(n&2);
        bvser32::Writer a(file);
        Roots(a,false);
        switch (n%5) {
        case 0: a.Write(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+20),{},{P(&a),p,0,0});break;
        case 2: Call(0x6bbd10,{P(&a)},{p});break;
        default: Call(n%5==3?0x6bba30:0x6bba80,{p},{P(&a)});break;
        }
        U owner[2]{};
        if (n&1) Check(Call(0x6bbe40,{0,0,0,0,0,P(&a)},{p+0x34,P(owner)})==P(&a));
        else Call(0x6bbeb0,{},{P(&a),p+0x34,P(owner)});
        Call(Word(type+0x50),{},{p});
    }
    void Load(FILE* file,U n) {
        U p=New();
        bvser32::Reader a(file);
        Roots(a,true);
        switch (n%5) {
        case 0: a.Read(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+28),{},{P(&a),p,0,0});break;
        case 2: Call(0x6bbc40,{P(&a)},{p});break;
        default: Call(n%5==3?0x6bba20:0x6bba70,{p},{P(&a)});break;
        }
        Check(Word(p+0x1c)==u && Word(p+0x20)==sim && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==P(&result) && Word(p+0x2c)==n%4);
        Check(Word(p+0x30)==(n&1?parent:0) && Byte(p+0x64)==bool(n&2));
        Check(Word(p+0x58)==floats::Bits(X(n)) && Word(p+0x5c)==floats::Bits(-1) &&
              Word(p+0x60)==floats::Bits(Y(n)));
        U owner[2]{},goal[9]{};
        Call(0x6bbf20,{P(goal)});
        if (n&1) Check(Call(0x6bbe00,{P(&a)},{P(goal),P(owner)})==P(&a));
        else Call(0x6bbe80,{0,0,0,0,P(&a)},{P(goal),P(owner)});
        for (U i=0;i<9;++i) Check(Word(p+0x34+i*4)==Cell(n,i) && goal[i]==Cell(n,i));
        if (n%5==0) Check(Call(0x6bb680,{0,p})==3 && Word(p+0x24)==1);
        if (n%5==4) Check(Call(0x6bb680,{0,p})==U(-1));
        Call(Word(type+0x50),{},{p});
    }
};
} // namespace cmdassistser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdassistser::Cases<cmdassistser::Original>(argc,argv,"cmdassistser32.tmp");
}
