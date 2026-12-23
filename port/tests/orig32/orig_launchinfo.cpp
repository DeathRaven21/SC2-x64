#include "bvser.h"
#include "statvalues.h"
#include "../launchinfo_fixture.h"

namespace launch {
using bvser32::Slot;
using bvser32::Word;
using bvser32::Lookup;
static U session,armies,strings;
static int __stdcall Counter(std::int64_t* p) { *p=SampleTime(); return 1; }
static int __stdcall Frequency(std::int64_t* p) { *p=10000000; return 1; }

static void SetText(U addr,const std::string& s) {
    Call(0x405770,{0,addr},{P(s.data()),U(s.size())});
}
static void ShowText(U addr) {
    const auto& t=*reinterpret_cast<stats32::Text*>(addr);
    String(std::string(t.c_str(),t.size));
}
static void Add(U set,U source) {
    U inserted[3]{};
    Call(0x404650,{0,0,0,0,source,P(inserted)},{set});
}
struct Driver {
    U storage[0xb4/4]{},ref[2]{};
    static void Init() {
        bvser32::Redirect();
        SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
        SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
        Check(Call64(0x519d60)==31);
        for (U a:{0xb5ea60,0x1068a30,0x106a780,0x106a7a0,0x106a7e0,0x106a800,
                  0x106a840,0x106a860,0x106a8a0,0xb661b0}) Call(a);
        auto describe=[](U type,U size) {
            Check(Word(type+8)==size && Word(type+0x14) && Word(type+0x1c));
            U mask=0;
            for (U i=0;i<6;++i) if (Word(type+0x48+4*i)) mask|=1u<<i;
            auto name=reinterpret_cast<const char*>(Call(Slot(type,3),{0,type}));
            std::printf("%s %d %u\n",name,int(Word(type+12)),mask);
        };
        describe(Lookup(0x153bb98),0x20);
        describe(Lookup(0x153bbbc),0x9c);
        session=Lookup(0x153bbe0);
        describe(session,0xb4);
        auto vector=Lookup(0x153bc08);
        describe(vector,16);
        armies=Call(Slot(vector,6),{0,vector});
        U stringType=Lookup(0x1535450);
        strings=Call(Slot(stringType,6),{0,stringType});
        Check(Word(Word(session+0x2c)+4)==Lookup(0x153bbbc));
        U absent[2]{};
        Call(Word(session+0x54),{},{P(absent),0});
        Check(!absent[0] && absent[1]==session);
    }
    Driver() {
        if (trial%2) Call(Word(session+0x48),{},{P(ref)});
        else Call(Word(session+0x54),{},{P(ref),P(storage)});
        Check(ref[0] && ref[1]==session);
    }
    ~Driver() {
        if (trial%2) Call(Word(session+0x50),{},{ref[0]});
        else Call(Word(session+0x5c),{},{ref[0]});
    }
    void Fill() {
        U p=ref[0];
        Check(Call(Slot(p,1),{0,p})==p && !Call(Slot(p,2),{0,p}));
        SetText(p+12,Text(1));
        SetText(p+0x28,Text(2));
        SetText(p+0x6c,Text(3));
        Word(p+0x64)=trial*0x9e3779b9u;
        Word(p+0x68)=~trial;
        Word(p+0x88)=trial&1;
        Word(p+0x8c)=trial;
        Word(p+0x90)=trial+2;
        Word(p+0x94)=trial+7;
        Word(p+0x98)=1;
        Word(p+0x9c)=31;
        Word(p+0xb0)=0x80000000u+trial;
        U map=Call(0xefe00e,{},{0x1578});
        Word(p+8)=Call(0x626fb0,{0,0,0,0,4},{map,4});
        Call(Slot(armies,2),{0,armies},{p+0x44,Armies()+4});
        Call(Slot(armies,2),{0,armies},{p+0x44,Armies()});
        for (U i=0;i<Armies();++i) {
            U element[2]{};
            Call(Slot(armies,0),{0,armies},{P(element),p+0x44,i});
            Check(element[1]==Lookup(0x153bb98) && element[0]==Word(p+0x48)+32*i);
            for (U j=0;j<(i+trial)%9;++j) Add(element[0],Source(i,j));
        }
        stats32::Text lexical{};
        U type=Lookup(0x153bc08),v[]{p+0x44,type};
        Call(Slot(type,4),{0,type},{P(&lexical),P(v)});
        Lexical(stats32::Take(lexical),reinterpret_cast<void*>(p+0x44));
        Call(0xa74f90,{0,0,p+0x54},{Players()});
        for (U i=0;i<Players();++i) {
            U item=Word(p+0x58)+36*i;
            Word(item)=i;
            SetText(item+4,Text(i+30));
            Word(item+32)=i+900;
        }
        Call(Slot(strings,2),{0,strings},{p+0xa0,Teams()});
        for (U i=0;i<Teams();++i) SetText(Word(p+0xa4)+28*i,Text(i+4));
    }
    static void Describe(U p) {
        Print(U(Word(p+8)!=0));
        ShowText(p+12); ShowText(p+0x28);
        U n=Call(Slot(armies,1),{0,armies},{p+0x44});
        Print(n);
        for (U i=0;i<n;++i) {
            U a=Word(p+0x48)+32*i;
            Print(Word(a)); Print((Word(a+12)-Word(a+8))/4u);
            for (U q=Word(a+8);q!=Word(a+12);q+=4) Print(Word(q));
        }
        Print((Word(p+0x5c)-Word(p+0x58))/36u);
        for (U item=Word(p+0x58);item!=Word(p+0x5c);item+=36) {
            Print(Word(item)); ShowText(item+4); Print(Word(item+32));
        }
        Print(Word(p+0x64)); Print(Word(p+0x68)); ShowText(p+0x6c);
        Print(Word(p+0x88)&255u); Print(Word(p+0x8c)); Print(Word(p+0x90));
        Print(Word(p+0x94)); Print(Word(p+0x98)&255u); Print(Word(p+0x9c));
        n=Call(Slot(strings,1),{0,strings},{p+0xa0});
        Print(n);
        for (U i=0;i<n;++i) ShowText(Word(p+0xa4)+28*i);
        Print(Word(p+0xb0));
    }
    void Describe() { Describe(ref[0]); }
    void Restart() {
        U saved[0xb0/4]{},s=P(saved),copy[2]{};
        Check(Call(0x5e5660,{0,0,0,0,s})==s);
        Check(!Call(Slot(s,1),{0,s}) && Call(Slot(s,2),{0,s})==s);
        Call(Slot(s,3),{0,s},{P(copy)});
        Check(!copy[0] && !copy[1]);
        auto p=ref[0];
        Call(Slot(p,3),{0,p},{s+0xa8});
        Call(Slot(s,3),{0,s},{P(copy)});
        Check(copy[0]==Word(s+0xa8) && Word(copy[1]+4)==2);
        if (Armies()) Add(Word(p+0x48),1024);
        Describe(copy[0]);
        Call(0x5e5560,{P(copy)});
        Call(Slot(s,0),{0,s},{0});
    }
    void PrepareLoad(Driver& input) {
        U p=ref[0],dst=p+0x44,src=input.ref[0]+0x44;
        if (trial%2) Call(Slot(armies,2),{0,armies},{dst,Armies()+7});
        else if (Armies()) Call(Slot(armies,2),{0,armies},{dst,1});
        if (Armies()) Word(Word(dst+4)+4)=0x55555555;
        Check(Call(0x5e58a0,{dst,0,0,0,src})==dst);
        Check(Call(0x5e58a0,{dst,0,0,0,dst})==dst);
        if (Armies()) Check(Word(Word(dst+4)+4)==0x55555555);
        Describe();
        SetText(p+12,"old"); SetText(p+0x28,"stale data"); SetText(p+0x6c,"");
        Word(p+0x64)=0; Word(p+0x68)=0; Word(p+0x88)^=1;
        Word(p+0xb0)=0;
        Call(Slot(strings,2),{0,strings},{p+0xa0,1});
        SetText(Word(p+0xa4),"old team");
        Call(Slot(armies,2),{0,armies},{dst,3});
    }
    void Save(FILE* f) { bvser32::Writer a(f); a.Write(session,reinterpret_cast<void*>(ref[0])); }
    void Load(FILE* f) { bvser32::Reader a(f); a.Read(session,reinterpret_cast<void*>(ref[0])); }
};
} // namespace launch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return launch::Run<launch::Driver>(argc,argv,"launch_orig.tmp");
}
