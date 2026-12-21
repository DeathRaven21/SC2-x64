#include "unit_records.h"
#include "../unitrecords_fixture.h"

namespace unitrecords {
using namespace bvser32;
struct Original {
    unit32::Unit actor,other;
    U unit=0,cache=0,damage=0,formationType=0;
    // A borrowed, pre-registered IFormationInstance. Only its original RTTI
    // and identity are consulted; no concrete formation runs in this test.
    U locator[5]{0,0,0,0x153efbc,0},vt[2]{P(locator),0};
    U formation[4]{P(vt+1),0,P(formation+2),P(formation+2)};

    Original() {
        Redirect();
        unit32::RegisterUnits();
        for (U f:{0x1067060,0x10670c0,0x1067330,0x106bf70,0x106bf90,0x106bfb0,0x106bff0,0x106c010}) Call(f);
        for (U f:{0x795100,0x795130,0x7a3550,0x795160,0x7952c0,0x7952f0,0x7a35b0,0x795320,
                  0x7953f0,0x795420,0x7a3610,0x795450}) Call(f);
        unit32::RegisterRecords();
        Call(0xb661b0);
        unit=Lookup(0x1541984);
        formationType=Lookup(0x153efbc);
        cache=Lookup(0x1551c2c);
        damage=Lookup(0x1551c4c);
        Check(cache && damage && unit && formationType);
        Check(Word(cache+8)==40 && Word(damage+8)==16 && Word(damage+0x18)==0x795350);
        Check(Call(0x7a4a60)==cache && Call(0x7a4a80)==damage);
        for (U t:{cache,damage}) std::puts(reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})));
        for (U f:{0x795030,0x795090,0x795210,0x795270}) {
            U v[26]{};
            Call(0xb5cb00,{0,P(v)});
            Call(f,{0,P(v),0,0,P(v)},{0});
            Check(v[0]==0x131f4a4);
        }
        Call(0x7950d0);
        Call(0x7952b0);
    }
    ~Original() { unit32::FinishRecords(); }
    U UnitFor(U link) { return link==1 ? actor.Obj():link==2 ? other.Obj():0; }
    void Bind(U a,bool reading) {
        U refs[][2]{{actor.Obj(),unit},{other.Obj(),unit},{P(formation),formationType}};
        for (auto& ref:refs) {
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
        Check(Call(0x6afe20,{},{P(refs[2])})==P(formation));
    }
    static float& F(U p) { return *reinterpret_cast<float*>(p); }
    void Clear(U p) {
        Call(0x664000,{p+4,0});
        std::memset(reinterpret_cast<void*>(p),0,40);
        std::memset(reinterpret_cast<void*>(actor.Obj()+0x97c),0,16);
        Check(!Word(actor.Obj()+4) && !Word(other.Obj()+4));
    }
    void Save(FILE* file,U i) {
        Data d{i};
        U u=actor.Obj(),p=u+0x88c;
        Word(p)=d.Formation()?P(formation):0;
        Call(0x664000,{p+4,UnitFor(d.Link())});
        Word(p+12)=d.Word();
        Word(p+16)=d.Flag();
        for (U j=0;j<5;++j) F(p+20+4*j)=Scalar(i+j);
        U list[13]{},records[13][4]{};
        Word(u+0x980)=P(list);
        Word(u+0x984)=Word(u+0x988)=P(list+d.Count());
        for (U j=0;j<d.Count();++j) {
            U link=d.Source(j);
            if (link==3) continue;
            U r=list[j]=P(records[j]);
            Call(0x664000,{r,UnitFor(link)});
            F(r+8)=d.Amount(j);
            Word(r+12)=d.Tick(j);
        }
        {
            Writer w(file);
            U a=P(&w),owner[2]{};
            Bind(a,false);
            w.Write(cache,reinterpret_cast<void*>(p));
            Check(Call(0x6afdf0,{P(owner),Word(p)},{a})==a);
            Call(0x7a1bd0,{a,0,0,0,u});
            U owned[4]{};
            if (i%3) Call(0x664000,{P(owned),other.Obj()});
            F(P(owned)+8)=Scalar(i+1);
            owned[3]=i*7919;
            Check(Call(0x7a6e50,{P(owner),i%3?P(owned):0},{a})==a);
            Call(0x664000,{P(owned),0});
            if (i%5==0) {
                U r[4]{},ref[2]{};
                Call(0x664000,{P(r),other.Obj()});
                F(P(r)+8)=Scalar(i);
                r[3]=i;
                Call(0x7a5900,{P(r),0,0,0,P(ref)});
                Check(ref[0]==P(r) && ref[1]==damage);
                Call(0x7a5940,{P(r),0,0,0,0,a});
                Call(0x664000,{P(r),0});
            }
        }
        for (U j=0;j<d.Count();++j) if (list[j]) Call(0x664000,{list[j],0});
        Clear(p);
    }
    void Load(FILE* file,U i) {
        Data d{i};
        U u=actor.Obj(),p=u+0x88c;
        Reader r(file);
        U a=P(&r),owner[2]{},borrowed=0;
        Bind(a,true);
        if (i%3==0) {
            U v=Call(0xefe00e,{},{80});
            std::memset(reinterpret_cast<void*>(v),0,80);
            Word(u+0x980)=v;
            Word(u+0x984)=Word(u+0x988)=v+80;
        }
        r.Read(cache,reinterpret_cast<void*>(p));
        Call(0x6afd90,{P(owner),0,0,0,a,P(&borrowed)});
        Call(0x7a1c60,{a},{u});
        U info=Call(0xb66610,{},{a,P(owner)}),owned=Word(info);
        Check(bool(owned)==bool(i%3));
        if (owned) {
            Check(Word(info+4)==damage && Word(owned)==other.Obj()+4);
            Check(F(owned+8)==Scalar(i+1) && Word(owned+12)==i*7919);
            Word(info+16)=2;
            Call(0x7a58c0,{},{owned});
        }
        if (i%5==0) {
            U result[6]{};
            Call(0x7a58f0,{0,0,0,0,P(result)});
            Check(result[0] && result[1]==damage && result[4]==1);
            Call(0x7a5930,{a,result[0]});
            Check(Word(result[0])==other.Obj()+4 && F(result[0]+8)==Scalar(i) && Word(result[0]+12)==i);
            Call(0x7a58c0,{},{result[0]});
        }
        Check(Word(p)==borrowed && borrowed==(d.Formation()?P(formation):0));
        Check(Word(p+4)==(d.Link()?UnitFor(d.Link())+4:0));
        Check(Word(p+12)==d.Word() && Word(p+16)==d.Flag());
        for (U j=0;j<5;++j) Check(F(p+20+4*j)==Scalar(i+j));
        U v=Word(u+0x980);
        Check(Word(u+0x984)==v+4*d.Count());
        for (U j=0;j<d.Count();++j) {
            U t=Word(v+4*j),link=d.Source(j);
            Check((t==0)==(link==3));
            if (t) Check(Word(t)==(link?UnitFor(link)+4:0) && F(t+8)==d.Amount(j) && Word(t+12)==d.Tick(j));
            Call(0x7a58c0,{},{t});
        }
        if (v) Call(0xefe003,{},{v});
        Clear(p);
    }
};
} // namespace unitrecords
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<unitrecords::Original>(argc>1?std::atoi(argv[1]):1024);
}
