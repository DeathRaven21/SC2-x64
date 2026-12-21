#include "command_build.h"
#include "../cmdmoveser_fixture.h"
#include <cstring>

namespace cmdmoveser {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using bvser32::Reader;
using bvser32::Writer;
using cmdlist32::Bind;
static U moveType,formType,channel,listener;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit unit;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),sim=P(raw);
    U parent=cmdbuild32::NewChild(),result=0;
    cmdlist32::Command cmd;
    Original() { Word(u+0x1ac)=sim; }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x1066f80,0x1066fa0,0x106bf70,0x106bf90,0x106bfb0,0x106bff0,0x106c010,
                  0x106de80,0x106dea0,0x665300,0x665360,
                  0x10733c0,0x10733e0,0x1073420,0x1073440,0xb661b0}) Call(f);
        channel=bptest::Describe(0x1543034,8);
        listener=bptest::Describe(0x1543070,12);
        moveType=bptest::Describe(0x1548ccc,0x74);
        formType=bptest::Describe(0x1548cf0,0x64);
        unit32::Unit unit;
        U sim[0x28/4]{};
        Word(unit.Obj()+0x1ac)=P(sim);
        for (U type:{moveType,formType}) {
            U ref[2]{},buf[0x74/4]{};
            Call(Word(type+0x54),{},{P(ref),P(buf)});
            Check(ref[0]==P(buf) && ref[1]==type && !buf[7]);
            Word(P(buf)+0x1c)=unit.Obj();
            U entry[2]{};
            Call(0x6659a0,{},{P(entry),P(buf)+0x30});
            Check(entry[0]==P(buf) && entry[1]==type);
            Call(Word(type+0x5c),{},{P(buf)});
            Call(Word(type+0x50),{},{0});
            bptest::ReleaseType(type);
        }
    }
    static void Finish() {
        bptest::ReleaseType(channel);
        bptest::ReleaseType(listener);
        for (U f:{0x10a9660,0x10a9600,0x10a95d0,0x10a9570,0x10a6010,0x10a5b90,0x10a5b80,
                  0x10a4650,0x10a4680,0x10a46b0,0x10a4710,0x10a4620,0x10a45c0,0x10a45b0}) Call(f);
        cmdbuild32::Finish();
    }
    struct Pair {
        U move=0,form=0;
        cmdqueue32::Ring nav;
        Pair() {
            U ref[2]{};
            Call(0x6ebc10,{},{P(ref)});
            Check(ref[0] && ref[1]==moveType);
            move=ref[0];
            Call(0x6ebd20,{},{P(ref)});
            Check(ref[0] && ref[1]==formType);
            form=ref[0];
        }
        ~Pair() {
            Call(0x6ebda0,{},{form});
            Call(0x6ebc90,{},{move});
            Check(nav.next==&nav);
        }
        static cmdqueue32::Ring& Link(U p) {
            return *reinterpret_cast<cmdqueue32::Ring*>(p+0x34);
        }
    };
    template<class A> void Roots(A& a,Pair& pair,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        Bind(a,reading,pair.move,moveType);
        Bind(a,reading,pair.form,formType);
    }
    void Save(FILE* file,U n) {
        Pair pair;
        U a=pair.move,b=pair.form;
        Word(a+0x1c)=Word(b+0x1c)=u;
        Word(a+0x20)=Word(b+0x20)=sim;
        Word(a+0x24)=n&3;Word(b+0x24)=n>>1;
        Word(a+0x28)=P(&result);Word(b+0x28)=a+0x2c;
        Word(a+0x2c)=n%4;Word(b+0x2c)=(n+1)%4;
        Word(a+0x54)=n&1?parent:0;
        Word(a+0x58)=Word(b+0x58)=floats::Bits(X(n));
        Word(a+0x5c)=Word(b+0x54)=floats::Bits(Y(n));
        if (n&4) Call(0x630af0,{a+0x60,cmd.Addr()});
        Word(b+0x60)=n&8?cmd.Addr():0;
        for (int i=0;i<6;++i) Byte(a+0x68+i)=(n>>i)&1;
        Word(a+0x70)=floats::Bits(Radius(n));
        Byte(b+0x5c)=bool(n&64);
        if (n&16) Pair::Link(a).Add(pair.nav);
        if (n&32) Pair::Link(b).Add(pair.nav);
        Writer w(file);
        Roots(w,pair,false);
        if (n%3==1) {
            Call(0x6eaf70,{},{P(&w),a,0,0});
            Call(0x6eb840,{},{P(&w),b,0,0});
        } else if (n%3==2) {
            Call(0x6ec700,{P(&w)},{a});
            Call(0x6ec8f0,{P(&w)},{b});
        } else {
            w.Write(moveType,reinterpret_cast<void*>(a));
            w.Write(formType,reinterpret_cast<void*>(b));
        }
        w.Write(channel,&pair.nav);
    }
    void Load(FILE* file,U n) {
        Pair pair;
        U a=pair.move,b=pair.form;
        Reader r(file);
        Roots(r,pair,true);
        if (n%3==1) {
            Call(0x6eaf60,{},{P(&r),a,0,0});
            Call(0x6eb830,{},{P(&r),b,0,0});
        } else if (n%3==2) {
            Call(0x6ec5e0,{P(&r)},{a});
            Call(0x6ec850,{P(&r),b});
        } else {
            r.Read(moveType,reinterpret_cast<void*>(a));
            r.Read(formType,reinterpret_cast<void*>(b));
        }
        Check(Word(a+0x1c)==u && Word(b+0x1c)==u && Word(a+0x20)==sim && Word(b+0x20)==sim);
        Check(Word(a+0x28)==P(&result) && Word(b+0x28)==a+0x2c);
        Check(Word(a+0x54)==(n&1 ? parent:0));
        Check(Word(a+0x60)==(n&4 ? cmd.Addr()+4:0) && Word(b+0x60)==(n&8 ? cmd.Addr():0));
        Check(Word(a+0x58)==floats::Bits(X(n)) && Word(a+0x5c)==floats::Bits(Y(n)));
        Check(Word(b+0x54)==floats::Bits(Y(n)) && Word(b+0x58)==floats::Bits(X(n)));
        for (int i=0;i<6;++i) Check(Byte(a+0x68+i)==((n>>i)&1));
        Check(Byte(b+0x5c)==bool(n&64) && Word(a+0x24)==(n&3) && Word(b+0x24)==(n>>1));
        Check(Word(a+0x70)==(n%17?floats::Bits(Radius(n)):0x7fc12345u));
        r.Read(channel,&pair.nav);
        auto* entry=pair.nav.next;
        if (n&16) { Check(entry==&Pair::Link(a));entry=entry->next; }
        if (n&32) { Check(entry==&Pair::Link(b));entry=entry->next; }
        Check(entry==&pair.nav);
    }
};
} // namespace cmdmoveser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdmoveser::Cases<cmdmoveser::Original>(argc,argv,"cmdmoveser32.tmp");
}
