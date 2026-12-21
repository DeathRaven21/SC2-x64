#include "command_build.h"
#include "../guardser_fixture.h"

namespace guardser {
using bvser32::Word;
using cmdlist32::Bind;
using floats::Bits;
static U types[2];
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit unit,target;
    cmdlist32::Command cmd;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),parent=cmdbuild32::NewChild(),result=0;
    Original() {
        Word(unit.Obj()+0x1ac)=Word(target.Obj()+0x1ac)=sim;
        Word(cmd.Addr()+0x34)=Word(cmd.Addr()+0x38)=cmd.Addr()+0x34;
    }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0xb6fe20,0xb703a0,0x1067e10,0x1067e30,0x1067f30,0x1067f50,0x1097ec0,
                  0x106fe10,0x106fe30,0x106fe70,0x106fe90,
                  0x6daef0,0x6daf20,0x6dc560,0x6daf50,0x6e0d30,0x6e0d60,0x6e4980,0x6e0d90,
                  0x1072260,0x1072280,0x1072b70,0x1072b90,0xb661b0}) Call(f);
        types[0]=bptest::Describe(0x15485f0,0xb8);
        types[1]=bptest::Describe(0x1548914,0x9c);
        unit32::Unit unit;
        for (U k=0;k<2;++k) {
            U type=types[k],buf[0xb8/4]{},ref[2]{},other[2]{},slots[26]{};
            Check(Call(k?0x6e4a00:0x6dc5e0)==type);
            Call(k?0x6e4960:0x6dc540,{P(slots)});
            for (U j:{18,20,21,23}) Check(slots[j]==Word(type+j*4));
            for (U j:{18,20,21,23}) slots[j]=0;
            Call(k?0x6e49e0:0x6dc5c0,{P(slots)});
            Call(k?0x6e49f0:0x6dc5d0,{P(slots)});
            for (U j:{18,20,21,23}) Check(slots[j]==Word(type+j*4));
            Call(Word(type+0x54),{},{P(ref),P(buf)});
            Check(ref[0]==P(buf) && ref[1]==type && !buf[7]);
            buf[7]=unit.Obj();
            Call(k?0x6e4c10:0x6dc7f0,{P(buf),0,0,0,P(other)});
            Check(other[0]==P(buf) && other[1]==type);
            Call(Word(type+0x5c),{},{P(buf)});
            Call(Word(type+0x50),{},{0});
            bptest::ReleaseType(type);
        }
    }
    static void Finish() {
        for (U k=0;k<2;++k) for (U j=0;j<2;++j) {
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});tmp[0]=Word(types[k]);
            Call(k?0x6e0d00:0x6daec0,{0,0,0,0,P(tmp)});
            Check(tmp[12]-tmp[11]==40 && Word(tmp[11]+4)==cmdbuild32::taskType);
            Check(Word(tmp[11]+24)==bvser32::Lookup(0x1547480) && Word(tmp[11]+28)==0x30);
            U destroy=k?(j?0x6e0c60:0x6e0cc0):(j?0x6dae20:0x6dae80);
            Call(destroy,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        for (U f:{0x10a93c0,0x10a9360,0x10a9120,0x10a90c0,
                  0x10a7720,0x10a76c0,0x10a7690,0x10a7680,
                  0x109d490,0x109d430,0x109d2e0,0x109d2d0}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,target.Obj(),cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
    }
    U New(U type) {
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    void Delete(U type,U p) {
        Call(Word(type+0x50),{},{p});
        Check(!Word(target.Obj()+4) && !Word(target.Entity()+4) && !Word(cmd.Addr()+4));
    }
    void Fields(U p,U n,bool reading) {
        U b=Pattern(n),k=Kind(n);
        auto field=[&](U offset,U value) {
            if (reading) Check(Word(p+offset)==value);
            else Word(p+offset)=value;
        };
        auto flag=[&](U offset,bool value) {
            if (reading) Check(Byte(p+offset)==value);
            else Byte(p+offset)=value;
        };
        auto weak=[&](U offset,U obj) {
            U link=p+offset;
            if (reading) Check(Word(link)==(obj?obj+4:0));
            else if (obj) {
                Word(link)=obj+4;Word(link+4)=Word(obj+4);Word(obj+4)=link;
            }
        };
        auto point=[&](U offset,float x,float y,float z) {
            field(offset,Bits(x));field(offset+4,Bits(y));field(offset+8,Bits(z));
        };
        field(0x1c,unit.Obj());field(0x20,sim);field(0x24,n%5);
        field(0x28,P(&result));field(0x2c,n%4);field(0x3c,b&1?parent:0);
        weak(0x40,b&2?cmd.Addr():0);
        weak(0x48,b&4?cmd.Addr():0);
        field(0x50,(n/2)%3);weak(0x54,b&8?target.Entity():0);
        point(0x5c,X(n),-1,Y(n));
        field(0x68,n%8-1);flag(0x6c,b&16);
        flag(0x70,b&32);
        for (U j=0;j<(k?6u:1u);++j) flag(0x71+j,b&(128u<<j));
        weak(k?0x78:0x74,b&64?target.Obj():0);
        point(k?0x80:0x7c,Y(n),X(n),3);
        point(k?0x90:0x88,3,Y(n),X(n));
        if (k) field(0x8c,(b&65535)|(~b<<16));
        else for (U j=0;j<9;++j) field(0x94+4*j,Cell(n,j));
        Check(Word(cmd.Addr()+0x34)==cmd.Addr()+0x34);
    }
    void Save(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        Fields(p,n,false);
        bvser32::Writer a(file);
        Roots(a,false);
        switch (Mode(n)) {
        case 0: a.Write(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+20),{},{P(&a),p,0,0});break;
        case 2: Call(k?0x6e5010:0x6dcbd0,{P(&a)},{p});break;
        case 3: Call(k?0x6e4c00:0x6dc7e0,{p},{P(&a)});break;
        default: Call(k?0x6e4c50:0x6dc830,{p},{P(&a)});break;
        }
        Delete(type,p);
    }
    void Load(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        bvser32::Reader a(file);
        Roots(a,true);
        switch (Mode(n)) {
        case 0: a.Read(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+28),{},{P(&a),p,0,0});break;
        case 2: Call(k?0x6e4e10:0x6dc9f0,{P(&a)},{p});break;
        case 3: Call(k?0x6e4bf0:0x6dc7d0,{p},{P(&a)});break;
        default: Call(k?0x6e4c40:0x6dc820,{p},{P(&a)});break;
        }
        Fields(p,n,true);
        Delete(type,p);
    }
};
} // namespace guardser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return guardser::Cases<guardser::Original>(argc,argv,"guardser32.tmp");
}
