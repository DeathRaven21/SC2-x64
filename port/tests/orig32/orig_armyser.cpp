#include "army_archive.h"
#include "../armyser_fixture.h"

namespace armyser {
using namespace bvser32;
static U armyType;
static U Raw(float f) { U n; std::memcpy(&n,&f,4); return n; }
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U Allocate(U n) { return Call(0xefe00e,{},{n}); }

struct Original {
    U sim=0x1381b24;
    static void Register() {
        armyserde32::Register();
        armyType=bptest::Describe(0x1558c08,0x320);
        Require(Call(0x81bd80)==Lookup(0x1558de8));
        U desc[]{0x1558e68,0x1558e84,0x1558ea4,0x1558ec8};
        U casts[]{0x81c520,0x81c700,0x81c8f0,0x81cad0};
        U sample=0;
        for (U n=0;n<4;++n) {
            U t=Call(0x81ccc0+n*32);
            Require(t && t==Lookup(desc[n]));
            U ref[]{P(&sample),t};
            Require(Call(casts[n],{},{P(ref)})==ref[0]);
        }
        Require(Word(armyType+20)==0x8106b0 && Word(armyType+28)==0x8106a0);
    }
    static void Finish() { armyserde32::Finish(); }
    void Fill(U a,const Sample& d) {
        Word(a+0x268)=P(&sim);
        Word(a+8)=d.Army();
        auto* variable=reinterpret_cast<army32::Variable*>(a+0x88);
        variable->SetName(Name(d.i)); variable->Add(0x58,d.i+5);
        auto argument=d.Argument();
        Call(0x405770,{0,a+0x298},{P(argument.c_str()),U(argument.size())});
        Word(a+0x308)=Raw(d.Cap());
        Byte(a+0x30c)=!!(d.i&32);
        Word(a+0x300)=d.Value(0); Word(a+0x304)=d.Value(0)+d.Count();
        U type=Lookup(0x1558de8),index=Call(Slot(type,6),{0,type});
        Call(Slot(index,2),{0,index},{a+0x2f0,d.Count()});
        U cap=d.Path(1);
        Call(0x81ad50,{3,0,P(&cap)},{a+0x310});
        if (d.i&128) { Word(a+0x314)=d.Path(2); Word(a+0x318)=d.Path(3); }
        for (U j=0;j<d.Count();++j) {
            U pair[13]{d.Key(j)},ref[2]{},out[2]{};
            Call(0x8153c0,{},{P(ref),P(pair+1)});
            pair[1]=d.Value(j); pair[2]=d.Value(j+2);
            auto name=Name(d.i+j);
            Call(0x405770,{0,P(pair)+24},{P(name.data()),U(name.size())});
            Call(0x812400,{a+0x280},{P(out),P(pair)});
            Require(out[1]&255);
            Call(0x8154c0,{},{P(pair+1)});
            U sync[]={d.Key(j),d.Value(j+4),d.Value(j+6)};
            Call(0x8115a0,{a+0x28c},{P(out),P(sync)});
            Require(out[1]&255);
        }
        if (d.Economy()) {
            U p=Word(a+0x274)=Allocate(0x84);
            Call(0x8a2f60,{p});
            Word(p)=P(&sim); Word(p+4)=d.Army(); Word(p+8)=Raw(d.Cap());
            Byte(p+0x78)=!!(d.i&16);
        }
        if (d.Stats()) {
            U p=Word(a+0x2b4)=Allocate(44);
            Require(Call(0x80ae40,{},{p,0})==p);
            U value=d.Value(5);
            Call(0x64e0b0,{0,p,0,0,0,P(&value)},{P("Units_Active")});
        }
        if (d.Influence()) {
            U p=Word(a+0x2b8)=Allocate(48);
            Require(Call(0x82ce90,{},{p})==p);
            Word(p)=a; Word(p+16)=16;
        }
        if (d.Queue()) {
            U p=Word(a+0x278)=Allocate(0x28);
            Require(Call(0x80b010,{},{p,a})==p);
            Word(p+0x20)=d.Value(9);
        }
        if (d.Dispatch()) {
            U p=Allocate(0x48);
            Require(Call(0x8bee80,{0,0,0,0,p})==p);
            Word(a+0x27c)=p+0x30;
            Word(p+0x1c)=a; Word(p+0x20)=P(&sim); Word(p+0x24)=d.Value(6);
            Word(p+0x2c)=d.Value(7);
            Byte(p+0x40)=d.i&1; Word(p+0x44)=Word(a+0x278);
            if (d.i&64) reinterpret_cast<research32::Ring*>(p+0x38)->Subscribe(
                *reinterpret_cast<research32::Ring*>(Word(p+0x44)));
        }
    }
    void Bind(U archive,U a,bool reading) {
        U refs[][2]{{P(&sim),Lookup(0x153feb4)},{a,armyType}};
        for (auto& ref:refs) {
            if (reading) Call(0xb668c0,{0,0,0,0,0,archive},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,archive});
        }
    }
    // The x86 build also emits separate instantiations of the operations
    // inlined into 0x81a760 and 0x81aa80. Alternate these on unframed cases.
    static void Fields(U a,U x,bool reading,U mode) {
        auto field=[&](U p,U load,U save,U input,U output) {
            U owner[2]{};
            if (mode==1) {
                if (reading) Require(Call(load,{x},{p,P(owner)})==x);
                else Require(Call(save,{0,0,0,0,0,x},{p,P(owner)})==x);
            } else if (reading) Call(input,{0,0,0,0,x},{p,P(owner)});
            else Call(output,{},{x,p,P(owner)});
        };
        auto owned=[&](U offset,U n) {
            constexpr U saves[]{0x81b990,0x81b9e0,0x81ba30,0x81ba90,0x81baf0,0x81bb50,0x81bba0};
            constexpr U loads[]{0x81b960,0x81b9b0,0x81ba00,0x81ba50,0x81bab0,0x81bb10,0x81bb70};
            constexpr U wrappers[]{0x81b1d0,0x81b200,0x81b230,0x81b260,0x81b2a0,0x81b2e0,0x81b320};
            U owner[2]{},p=a+offset;
            if (!reading) {
                if (mode==1) Require(Call(0x81b450+48*n,{p,P(owner)},{x})==x);
                else if (mode==2) Call(saves[n],{p,P(owner),0,0,0,x});
                else Require(Call(0x81bf20+160*n,{P(owner),Word(p)},{x})==x);
            } else if (mode==1) {
                if (n==2) Require(Call(wrappers[n],{0,0,0,0,p},{x,P(owner)})==x);
                else if (n>=3 && n<=5) Require(Call(wrappers[n],{x},{p,P(owner)})==x);
                else Require(Call(wrappers[n],{x,0,0,0,p},{P(owner)})==x);
            } else {
                if (n>=3 && n<=5) Call(loads[n],{0,0,0,0,0,x},{p,P(owner)});
                else Call(loads[n],{0,x,0,0,p,x},{P(owner)});
            }
        };
        auto scalar=[&](U offset,U saveSlot) {
            U p=a+offset;
            if (reading) Call(Slot(x,saveSlot+1),{0,x},{p});
            else Call(Slot(x,saveSlot),{0,x},{saveSlot==14 ? U(Byte(p)):Word(p)});
        };
        U owner[2]{};
        field(a,0x81b190,0x81b410,0x81b8f0,0x81b920);
        if (reading) Require(Call(0x63cb90,{P(owner),0,0,0,x,a+0x268})==x);
        else Require(Call(0x63cbf0,{P(owner),Word(a+0x268)},{x})==x);
        owned(0x26c,0); owned(0x270,1); owned(0x274,2);
        Call(Slot(x,reading ? 3 : 2),{0,x},{a+0x298});
        owned(0x2b4,3); owned(0x2b8,4); owned(0x278,5); owned(0x27c,6);
        field(a+0x280,0x81b350,0x81b5a0,0x81bbc0,0x81bbf0);
        field(a+0x28c,0x81b390,0x81b5e0,0x81bc30,0x81bc60);
        field(a+0x2f0,0x81b3d0,0x81b620,0x81bca0,0x81bcd0);
        scalar(0x300,8); scalar(0x304,8); scalar(0x308,3); scalar(0x30c,14);
        for (U offset:{0x310,0x314,0x318}) scalar(offset,9);
        if (reading) Call(0x810750,{},{a,x});
        else Call(0x810840,{x},{a});
    }
    void Write(FILE* file,U i) {
        armyserde32::Army army;
        Fill(army.p,{i});
        Writer w(file);
        Bind(P(&w),army.p,false);
        if (i%3) w.Write(armyType,army.words);
        else if ((i/3)%4) Fields(army.p,P(&w),false,(i/3)%4);
        else Call(0x8106b0,{},{P(&w),army.p,0,0});
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        armyserde32::Army army;
        U a=army.p;
        Reader r(file);
        Bind(P(&r),a,true);
        if (i%3) r.Read(armyType,army.words);
        else if ((i/3)%4) Fields(a,P(&r),true,(i/3)%4);
        else Call(0x8106a0,{},{P(&r),a,0,0});
        Require(Word(a+0x268)==P(&sim) && Word(a+8)==d.Army());
        Require(reinterpret_cast<const char*>(Call(0x80b690,{0,a}))==d.Argument());
        Require(Word(a+0x308)==Raw(d.Cap()) && Byte(a+0x30c)==!!(i&32));
        Require(Word(a+0x310)==d.Path(1) && Word(a+0x314)==d.Path(2) && Word(a+0x318)==d.Path(3));
        Require((Word(a+0x2f8)-Word(a+0x2f4))/40==d.Count() && Word(a+0x300)==d.Value(0));
        Require(Word(a+0x304)==d.Value(0)+d.Count());
        U it=Word(a+0x2f4);
        for (U j=0;j<d.Count();++j) {
            Require(Call(i&1 ? 0x81b860:0x81c310,{P(&it)})==it);
            Require(Word(it+8)==Word(it+12));
            Call(i&1 ? 0x81b870:0x81c320,{P(&it)});
        }
        Require(it==Word(a+0x2f8));
        Require(Word(a+0x288)==d.Count() && Word(a+0x294)==d.Count());
        Require(bool(Word(a+0x274))==d.Economy() && bool(Word(a+0x2b4))==d.Stats());
        Require(bool(Word(a+0x2b8))==d.Influence() && bool(Word(a+0x278))==d.Queue());
        Require(bool(Word(a+0x27c))==d.Dispatch());
        if (U stats=Word(a+0x2b4)) {
            U item=Call(0x8223f0,{},{stats,P("Units_Active")});
            Require(item && Word(item+0x24)==d.Value(5));
        }
        if (U e=Word(a+0x274)) {
            Require(Word(e)==P(&sim) && Word(e+4)==d.Army());
            Require(Byte(e+0x78)==!!(i&16) && Word(e+8)==Raw(d.Cap()));
        }
        if (U map=Word(a+0x2b8)) Require(Word(map)==a && Word(map+16)==16);
        if (U q=Word(a+0x278)) Require(Word(q+8)==a && Word(q+0x20)==d.Value(9));
        if (U dispatch=Word(a+0x27c)) {
            U p=dispatch-0x30;
            Require(Word(p+0x1c)==a && Word(p+0x20)==P(&sim) && Word(p+0x24)==d.Value(6));
            Require(Word(p+0x2c)==d.Value(7));
            if (d.i&64) Require(Word(Word(a+0x278)+4)==p+0x38);
            Require(Word(p+0x44)==Word(a+0x278) && Byte(p+0x40)==(i&1));
        }
    }
};
} // namespace armyser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<armyser::Original>(argc>1 ? std::atoi(argv[1]):512,"armyser32.tmp");
}
