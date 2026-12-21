#include "command_build.h"
#include "abilitybp.h"
#include "../jumpser_fixture.h"

namespace abilityarchive {
using namespace jumpser;
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using bvser32::Reader;
using bvser32::Writer;
using cmdlist32::Bind;
static U task,vec,element,idx,links,fxidx,abilities;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

static void CheckEntry(U p,U n,U i) {
    auto& str=*reinterpret_cast<reftest::Text*>(p);
    Check(std::string(reftest::Data(str),str.size)==Name(n,i));
    Check(Byte(p+28)==Enabled(n,i));
}
static void Copy(U p,U n,U i) {
    U source[]{p,element},dst[2]{},buf[8]{};
    Call(Word(element+0x4c),{},{P(dst),P(source)});
    Check(dst[0] && dst[0]!=p && dst[1]==element);
    CheckEntry(dst[0],n,i);
    Call(Word(element+0x50),{},{dst[0]});
    Call(Word(element+0x58),{},{P(dst),P(buf),P(source)});
    Check(dst[0]==P(buf) && dst[1]==element);
    CheckEntry(P(buf),n,i);
    Call(Word(element+0x5c),{},{P(buf)});
}

static void Resize(U v,U count) {
    Call(Slot(idx,2),{0,idx},{v,count});
    Check(Call(Slot(idx,1),{0,idx},{v})==count);
}
static void Fill(U v,U n) {
    Resize(v,Count(n)+2);
    for (U i=0;i<Count(n);++i) {
        U p=Word(v+4)+32*i;
        auto id=Name(n,i);
        Call(0x405770,{0,p},{P(id.c_str()),U(id.size())});
        Byte(p+28)=Enabled(n,i);
        if (!i) Copy(p,n,i);
    }
    Call(0x6b3150,{0,v},{Count(n)+11});
    Resize(v,Count(n));
    U other[4]{};
    Call(0x6b70e0,{v,0,P(other)});
    Check(!Word(v+4));
    Call(0x6b70e0,{v,0,P(other)});
    bptest::Lexical(vec,v);
}
static void Verify(U v,U n) {
    Check(Call(Slot(idx,1),{0,idx},{v})==Count(n));
    for (U i=0;i<Count(n);++i) {
        U ref[2]{};
        Call(Slot(idx,0),{0,idx},{P(ref),v,i});
        Check(ref[0]==Word(v+4)+i*32 && ref[1]==element);
        CheckEntry(ref[0],n,i);
    }
}

struct Original {
    unit32::Unit unit,target;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),result=0;
    cmdlist32::Command cmd;
    blueprint32::Spec rules;
    ability32::Ability bp{};
    U live[17]{},effect=P(live);
    Original() {
        Word(unit.Obj()+0x1ac)=Word(target.Obj()+0x1ac)=sim;
        bp.Init(rules,"test");
        Check(Call(0x73a480,{},{effect})==effect);
    }
    ~Original() {
        Check(!Word(effect+4) && !Word(target.Entity()+4));
        Call(0x735c20,{0,effect});
        Call(0x547410,{0,P(&bp)},{0});
    }
    static void Init() {
        cmdbuild32::Register();
        Call(0x1068810);
        for (U f:{0x10699c0,0x10699e0,0x106fe10,0x106fe30,0x106fe70,0x106fe90,
                  0x1068310,0x1080980,0x1077f60,0x10702b0,0x10702d0,0x10702f0,
                  0x1070330,0x1070370,0x1070390,0x10703d0,0x10703f0,0x1070410,0xb661b0}) Call(f);
        task=bptest::Describe(0x1547034,0xac);
        element=bptest::Describe(0x1546fe0,32);
        vec=bptest::Describe(0x1547088,16);
        links=bptest::Describe(0x1547160,16);
        idx=Call(Slot(vec,6),{0,vec});
        fxidx=Call(Slot(links,6),{0,links});
        abilities=Lookup(0x15470f8);
        Check(idx && fxidx && Word(task+20)==0x6b2e00 && Word(element+20)==0x6b2ae0);
        U ref[2]{},buf[8]{};
        Call(Word(element+0x54),{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==element && !buf[5] && !Byte(P(buf)+28));
        Call(Word(element+0x5c),{},{P(buf)});
        Call(Word(element+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==element && !Word(ref[0]+20) && !Byte(ref[0]+28));
        Call(Word(element+0x50),{},{ref[0]});
        Call(Word(task+0x50),{},{0});
    }
    static void Finish() {
        for (U t:{task,element,vec,links}) bptest::ReleaseType(t);
        for (U f:{0x10a8070,0x10a80d0,0x10a8130,0x10a7fb0,0x10a7f50,0x10a7f20,
                  0x10a7ef0,0x10a7e90,0x10a7e30,0x10ac750,0x10b2800,0x109dc20,
                  0x10a7720,0x10a76c0,0x10a7690,0x10a7680,0x10a0900,0x10a08f0}) Call(f);
        cmdbuild32::Finish();
    }
    struct Record {
        U storage[0xac/4]{},p;
        explicit Record(U n) {
            U ref[2]{};
            if (n&1) Call(Word(task+0x48),{},{P(ref)});
            else Call(Word(task+0x54),{},{P(ref),P(storage)});
            p=ref[0];
            Check(p && ref[1]==task && !Word(p+0x1c) && !Word(p+0x30));
        }
        ~Record() {
            Call(Word(task+(p==P(storage)?0x5c:0x50)),{},{p});
        }
    };
    template<class A> void Roots(A& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,target.Obj(),cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        Bind(a,reading,P(&bp),Lookup(0x15342b4));
        Bind(a,reading,effect,Lookup(0x154c5f8));
    }
    void Save(FILE* file,U n) {
        // 0x6b0063 falls inside the final store of the value constructor.
        U state[8]{},copy[8]{};
        auto id=Name(n,0);
        reftest::Text source;
        source.assign(id.data(),id.size());
        Check(Call(0x6b0070,{0,0,0,0,P(state)})==P(state));
        CheckEntry(P(state),0,0);
        Call(0x6b1f90,{0,0,0,0,P(state)});
        Check(Call(0x6b0040,{0,0,0,0,P(state)},{P(&source),U(Enabled(n,0))})==P(state));
        CheckEntry(P(state),n,0);
        Check(Call(0x6b62b0,{0,0,0,0,P(copy),P(state)})==P(copy));
        Call(0x6b1f90,{0,0,0,0,P(state)});
        CheckEntry(P(copy),n,0);
        Call(0x6b1f90,{0,0,0,0,P(copy)});
        U input[9]{},pos[3]{~0u,~0u,~0u};
        input[6]=floats::Bits(X(n)); input[8]=floats::Bits(Y(n));
        Check(Call(0x6b0020,{P(pos),P(input)})==P(pos));
        std::printf("xz %08x %08x %08x ",pos[0],pos[1],pos[2]);
        Record rec(n);
        U p=rec.p;
        Word(p+0x1c)=unit.Obj();Word(p+0x20)=sim;Word(p+0x24)=n%5;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        Word(p+0x30)=n&16?P(&bp):0;Word(p+0x34)=n&2?cmd.Addr():0;
        Word(p+0x38)=n%4;
        if (n&4) Call(0x664000,{p+0x3c,target.Entity()});
        Word(p+0x44)=floats::Bits(X(n));Word(p+0x48)=floats::Bits(-1);Word(p+0x4c)=floats::Bits(Y(n));
        Word(p+0x50)=n%10-1;Byte(p+0x54)=bool(n&8);
        if (n&1) Call(0x6b3c00,{0,n%7+2,p+0x58});
        else Call(Slot(fxidx,2),{0,fxidx},{p+0x58,n%7+2});
        for (U i=0;i<n%7;++i)
            if ((n+i)%3) Call(0x664000,{Word(p+0x5c)+8*i,effect});
        Call(Slot(fxidx,2),{0,fxidx},{p+0x58,n%7});
        U old[4]{},begin=0;
        Call(0x6b7280,{p+0x58,0,P(old)});
        Check(!Word(p+0x5c));
        Call(0x6b7280,{p+0x58,0,P(old)});
        Check(Call(0x6b8100,{P(&begin),p+0x58})==P(&begin) && begin==Word(p+0x5c));
        bptest::Lexical(links,p+0x58);
        Word(p+0x68)=Caps(n);
        U aid=Call(Slot(abilities,6),{0,abilities});
        Call(Slot(aid,2),{0,aid},{p+0x6c,n%5});
        for (U i=0;i<n%5;++i) {
            auto name=Name(n,i+1);
            U ab=Word(p+0x70)+32*i;
            Call(0x405770,{0,ab},{P(name.data()),U(name.size())});
            Byte(ab+28)=Enabled(n,i+1);
        }
        Fill(p+0x7c,n);
        auto label=Name(n,14);
        Call(0x405770,{0,p+0x8c},{P(label.data()),U(label.size())});
        Byte(p+0xa8)=n;
        Writer a(file);
        Roots(a,false);
        if (!(n%3)) a.Write(task,reinterpret_cast<void*>(p));
        else if (n%3==1) Call(0x6b2e00,{},{P(&a),p,0,0});
        else Call(0x6b96d0,{P(&a)},{p});
        if (n&2) {
            Call(0x6ba340,{},{P(&a),p+0x6c,0});
            Check(Call(0x6b9e60,{0,0,0,0,0,P(&a)},{p+0x7c,0})==P(&a));
        }
    }
    void Load(FILE* file,U n) {
        Check(!Word(effect+4) && !Word(target.Entity()+4));
        Record rec(n^1);
        U p=rec.p;
        Resize(p+0x7c,4);
        Call(Slot(fxidx,2),{0,fxidx},{p+0x58,1});
        Call(0x664000,{Word(p+0x5c),effect});
        Reader a(file);
        Roots(a,true);
        if (!(n%3)) a.Read(task,reinterpret_cast<void*>(p));
        else if (n%3==1) Call(0x6b2df0,{},{P(&a),p,0,0});
        else Call(0x6b9540,{P(&a)},{p});
        Check(Word(p+0x1c)==unit.Obj() && Word(p+0x20)==sim && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==P(&result) && Word(p+0x2c)==n%4);
        Check(Word(p+0x30)==(n&16?P(&bp):0) && Word(p+0x34)==(n&2?cmd.Addr():0));
        Check(Word(p+0x38)==n%4 && Word(p+0x3c)==(n&4?target.Entity()+4:0));
        Check(Word(p+0x44)==floats::Bits(X(n)) && Word(p+0x48)==floats::Bits(-1));
        Check(Word(p+0x4c)==floats::Bits(Y(n)) && Word(p+0x50)==n%10-1 && Byte(p+0x54)==bool(n&8));
        Check(Word(p+0x68)==Caps(n) && Word(p+0x74)-Word(p+0x70)==(n%5)*32);
        for (U i=0;i<n%5;++i) CheckEntry(Word(p+0x70)+32*i,n,i+1);
        Check(Call(Slot(fxidx,1),{0,fxidx},{p+0x58})==n%7);
        for (U i=0;i<n%7;++i) {
            U ref[2]{},alt[2]{},it=0;
            Check(Call(0x6b5b40,{P(&it),p+0x5c},{i})==P(&it));
            Check(Call(0x6b3c40,{p+0x58,0,i})==it);
            Check(Call(0x6b6f40,{it,0,0,0,P(alt)})==P(alt));
            Call(Slot(fxidx,0),{0,fxidx},{P(ref),p+0x58,i});
            Check(ref[0]==Word(p+0x5c)+i*8 && ref[1]==Lookup(0x1547058));
            Check(alt[0]==ref[0] && alt[1]==ref[1]);
            Check(Word(ref[0])==((n+i)%3?effect+4:0));
        }
        Verify(p+0x7c,n);
        if (n&2) {
            a.Read(abilities,reinterpret_cast<void*>(p+0x6c));
            a.Read(vec,reinterpret_cast<void*>(p+0x7c));
            Verify(p+0x7c,n);
            Check(Word(p+0x74)-Word(p+0x70)==(n%5)*32);
            for (U i=0;i<n%5;++i) CheckEntry(Word(p+0x70)+32*i,n,i+1);
        }
        auto& label=*reinterpret_cast<reftest::Text*>(p+0x8c);
        Check(std::string(reftest::Data(label),label.size)==Name(n,14) && Byte(p+0xa8)==(n&255));
    }
};
} // namespace abilityarchive
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdmoveser::Cases<abilityarchive::Original>(argc,argv,"abilityarchive32.tmp");
}