#include "command_build.h"
#include "../jumpser_fixture.h"

namespace jumpser {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using bvser32::Reader;
using bvser32::Writer;
using cmdlist32::Bind;
static U jump,vec,element,idx,events;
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
    Call(0x6b5220,{0,v},{Count(n)+11});
    Resize(v,Count(n));
    U other[4]{};
    Call(0x6b71b0,{v,0,P(other)});
    Check(!Word(v+4));
    Call(0x6b71b0,{v,0,P(other)});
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
    unit32::Unit unit;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),sim=P(raw),parent=cmdbuild32::NewChild(),result=0;
    cmdlist32::Command cmd;
    Original() { Word(u+0x1ac)=sim;Byte(u+0x18d)=1; }
    ~Original() { Check(!cmd.head);Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x1069960,0x1069980,0x10699c0,0x10699e0,0x106de80,0x106dea0,
                  0x106e3c0,0x106e3e0,0x10702d0,0x1070330,0x10703f0,
                  0x1072e40,0x1072e60,0xb661b0}) Call(f);
        events=Lookup(0x1543034);
        jump=bptest::Describe(0x1548a24,0x84);
        element=bptest::Describe(0x154700c,32);
        vec=bptest::Describe(0x15470f8,16);
        idx=Call(Slot(vec,6),{0,vec});
        Check(idx && Word(vec+0x14)==0x6b48a0 && Word(element+0x14)==0x6b2bd0);
        U slots[26]{},ref[2]{},buf[8]{};
        Call(0x6e6970,{P(slots)});
        for (U i=0;i<6;++i) Check(slots[18+i]==Word(jump+0x48+4*i));
        Call(Word(element+0x54),{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==element && !buf[5] && !Byte(P(buf)+28));
        Call(Word(element+0x5c),{},{P(buf)});
        Call(Word(element+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==element && !Word(ref[0]+20) && !Byte(ref[0]+28));
        Call(Word(element+0x50),{},{ref[0]});
        Call(Word(jump+0x50),{},{0});
    }
    static void Finish() {
        for (U t:{jump,element,vec}) bptest::ReleaseType(t);
        for (U f:{0x10a9470,0x10a9410,0x10a8010,0x10a80d0,0x10a7f20,0x10a7e90,
                  0x10a6010,0x10a5b90,0x10a5b80,0x10a0900,0x10a08f0,0x10a08c0,0x10a08b0}) Call(f);
        cmdbuild32::Finish();
    }
    struct Record {
        U storage[0x84/4]{},p;
        cmdqueue32::Ring channel;
        explicit Record(U n) {
            U ref[2]{};
            if (n&1) Call(Word(jump+0x48),{},{P(ref)});
            else {
                auto pattern=(n&2)?0x55555555u:0xaaaaaaaau;
                std::memset(storage,int(pattern&255),sizeof(storage));
                Call(Word(jump+0x54),{},{P(ref),P(storage)});
                Check(ref[0]==P(storage));
                for (U pos:{0x40,0x44,0x48}) Check(Word(ref[0]+pos)==pattern);
            }
            p=ref[0];
            Check(p && ref[1]==jump && !Word(p+0x1c) && !Word(p+0x3c) && !Word(p+0x4c));
            Check(Word(p+0x6c)==11 && !Word(p+0x74) && !Byte(p+0x80) && !Byte(p+0x81));
        }
        cmdqueue32::Ring& Link() { return *reinterpret_cast<cmdqueue32::Ring*>(p+0x34); }
        ~Record() {
            Call(Word(jump+(p==P(storage)?0x5c:0x50)),{},{p});
            Check(channel.next==&channel);
        }
    };
    template<class A> void Roots(A& a,Record& record,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        Bind(a,reading,record.p,jump);
    }
    void Save(FILE* file,U n) {
        Check(!cmd.head);
        Record record(n);
        U p=record.p;
        Word(p+0x1c)=u;Word(p+0x20)=sim;Word(p+0x24)=n&3;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        Word(p+0x3c)=n&2?parent:0;
        if (n&4) Call(0x630af0,{p+0x4c,cmd.Addr()});
        Word(p+0x54)=floats::Bits(Radius(n));
        Word(p+0x58)=U(int(n)-204);
        Word(p+0x40)=Word(p+0x64)=floats::Bits(X(n));
        Word(p+0x44)=Word(p+0x60)=floats::Bits(Y(n));
        Word(p+0x48)=Word(p+0x5c)=0x80000000u;
        Word(p+0x68)=Caps(n);Word(p+0x6c)=n%11;
        Byte(p+0x80)=bool(n&8);Byte(p+0x81)=bool(n&16);
        Fill(p+0x70,n);
        if (n&32) record.Link().Add(record.channel);
        Writer w(file);
        Roots(w,record,false);
        if (!(n%4)) w.Write(jump,reinterpret_cast<void*>(p));
        else if (n%4==1) Call(0x6e67c0,{},{P(&w),p,U(Version(n)),0});
        else if (n%4==2) Call(0x6e6f70,{U(Version(n)),p},{P(&w)});
        else Call(0x6e7300,{P(&w)},{p,U(Version(n))});
        w.Write(events,&record.channel);
    }
    void Load(FILE* file,U n) {
        Check(!cmd.head);
        Record record(n^1);
        U p=record.p;
        Resize(p+0x70,4);
        Reader r(file);
        Roots(r,record,true);
        if (!(n%4)) r.Read(jump,reinterpret_cast<void*>(p));
        else if (n%4==1) Call(0x6e67a0,{},{P(&r),p,U(Version(n)),0});
        else if (n%4==2) Call(0x6e6f60,{U(Version(n)),p},{P(&r)});
        else Call(0x6e7130,{P(&r)},{p,U(Version(n))});
        Check(Word(p+0x1c)==u && Word(p+0x20)==sim && Word(p+0x28)==P(&result));
        Check(Word(p+0x24)==(n&3) && Word(p+0x2c)==n%4);
        Check(Word(p+0x3c)==(n&2?parent:0) && Word(p+0x4c)==(n&4?cmd.Addr()+4:0));
        Check(Word(p+0x54)==(n%17?floats::Bits(Radius(n)):0x7fc12345u));
        Check(Word(p+0x40)==floats::Bits(X(n)) && Word(p+0x64)==floats::Bits(X(n)));
        Check(Word(p+0x44)==floats::Bits(Y(n)) && Word(p+0x60)==floats::Bits(Y(n)));
        Check(Word(p+0x48)==0x80000000u && Word(p+0x5c)==0x80000000u);
        Check(Word(p+0x58)==U(int(n)-204) && Word(p+0x68)==Caps(n));
        Check(Word(p+0x6c)==(Version(n)>0?n%11:11));
        Check(Byte(p+0x80)==bool(n&8) && Byte(p+0x81)==bool(n&16));
        Verify(p+0x70,n);
        r.Read(events,&record.channel);
        Check(record.channel.next==(n&32?&record.Link():&record.channel));
    }
};
} // namespace jumpser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdmoveser::Cases<jumpser::Original>(argc,argv,"jumpser32.tmp");
}
