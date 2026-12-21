#include "command_build.h"
#include "../guardser_fixture.h"

namespace podser {
using namespace guardser;
using bvser32::Word;
using cmdlist32::Bind;
static U types[2];

struct Original {
    unit32::Unit unit,target;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),parent=cmdbuild32::NewChild(),result=0;
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x10739e0,0x1073a00,0x1073a40,0x1073a60,0xb661b0}) Call(f);
        unit32::Unit blank;
        for (U k=0;k<2;++k) {
            U type=types[k]=bptest::Describe(k?0x1548fc8:0x1548fa4,0x3c);
            U buf[15]{},ref[2]{},other[2]{};
            if (k) {
                Check(Call(0x6f0470,{0,0,0,0,P(buf)})==P(buf));
                Check(buf[0]==0x1369f84 && !buf[7] && !buf[12] && !buf[13]);
                buf[7]=blank.Obj();Call(0x6f05b0,{},{P(buf)});
            }
            Call(Word(type+0x54),{},{P(ref),P(buf)});
            Check(ref[0]==P(buf) && ref[1]==type && !buf[7] && !buf[12] && !buf[13]);
            buf[7]=blank.Obj();
            Call(k?0x6f1520:0x6f1370,{},{P(other),P(buf)});
            Check(other[0]==P(buf) && other[1]==type);
            Call(Word(type+0x5c),{},{P(buf)});
            Call(Word(type+0x50),{},{0});
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});tmp[0]=Word(type);
            Call(k?0x6f1250:0x6f11d0,{},{P(tmp)});
            Check(tmp[12]-tmp[11]==20 && Word(tmp[11]+4)==cmdbuild32::taskType);
            Call(k?0x6f06f0:0x6ef6a0,{0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
            bptest::ReleaseType(type);
        }
    }
    static void Finish() {
        for (U f:{0x10a9880,0x10a9820,0x10a97f0,0x10a9790}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,target.Obj(),cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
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
        Check(!Word(target.Obj()+4) && !Word(target.Entity()+4));
    }
    void Fields(U p,U n,bool reading) {
        U b=Pattern(n);
        auto field=[&](U offset,U value) {
            if (reading) Check(Word(p+offset)==value);
            else Word(p+offset)=value;
        };
        auto weak=[&](U offset,U obj) {
            U link=p+offset;
            if (reading) Check(Word(link)==(obj?obj+4:0));
            else if (obj) {
                Word(link)=obj+4;Word(link+4)=Word(obj+4);Word(obj+4)=link;
            }
        };
        field(0x1c,unit.Obj());field(0x20,sim);field(0x24,n%7);
        field(0x28,P(&result));field(0x2c,n%4);
        field(0x30,b&1?parent:0);weak(0x34,b&2?target.Obj():0);
    }
    void Save(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        Fields(p,n,false);
        bvser32::Writer a(file);
        Roots(a,false);
        switch (Mode(n)) {
        case 0: a.Write(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+20),{},{P(&a),p,0,0});break;
        case 2: Call(k?0x6f18c0:0x6f1770,{P(&a)},{p});break;
        case 3: Call(k?0x6f12c0:0x6f1240,{p},{P(&a)});break;
        default: Call(k?0x6f1360:0x6f1340,{p},{P(&a)});break;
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
        case 2: Call(k?0x6f1820:0x6f16d0,{P(&a)},{p});break;
        case 3: Call(k?0x6f12b0:0x6f1230,{p},{P(&a)});break;
        default: Call(k?0x6f1350:0x6f1330,{p},{P(&a)});break;
        }
        Fields(p,n,true);
        Delete(type,p);
    }
};
} // namespace podser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return podser::Cases<podser::Original>(argc,argv,"podser32.tmp");
}
