#include "fx_base.h"
#include "../fxbeam_fixture.h"

namespace fxbeam {
using namespace bvser32;

struct Original : fxbase::Scene {
    U type;
    Original() {
        type=bptest::Describe(0x154c5d8,0x258);
        bptest::ReleaseType(type);
        Check(type==Call(0x7396e0) && Word(type+28)==0x737760 && Word(type+20)==0x737770);
        Check(Call(0x73a420)==Lookup(0x154c634));
        U t[26]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(type);
        Call(0x737750,{P(t)});
        Call(0x7393d0,{P(t)});
        Check(t[18]==0x739910 && t[21]==0x7399b0 && t[20]==0x739990 && t[23]==0x739a10);
        t[18]=t[20]=t[21]=t[23]=0;
        Call(0x7396c0,{P(t)});
        Call(0x7396d0,{P(t)});
        for (U i=18;i<24;++i) Check(t[i]==Word(type+4*i));
        Call(0x737710,{0,0,0,0,P(t)});
        Check(t[0]==0x131f4a4);
        Call(0x7377c0);
        Check(Call(0x7393f0)==0x18dc534);
        Call(0x739420,{0,0x18dc534});
        Call(0x7377f0);
        Check(Call(0x737790)==0x18dc534);
        Call(0xb661b0);
        U data[0x258/4]{},ref[2]{};
        for (U p:{P(data),0u}) {
            if (p) Call(0x7399b0,{},{P(ref),p});
            else Call(0x739910,{},{P(ref)});
            Check(ref[0] && ref[1]==type && (!p || ref[0]==p));
            Defaults(ref[0]);
            Check(Call(0x739ce0,{},{P(ref)})==ref[0]);
            Call(p?0x739a10:0x739990,{},{ref[0]});
        }
    }
    static void Defaults(U p) {
        bptest::CheckObject(p,Lookup(0x154c5f8));
        Check(Word(p)==0x136dd24 && !Word(p+0x150) && !Word(p+0x154));
        Check(!Word(p+0x158) && Word(p+0x160)==~0u && Word(p+0x164)==~0u);
        Check((Word(p+0x250)&65535u)==256);
        for (U j=0;j<28;++j) Check(Word(p+0x184+4*j)==(j%7?0:0x3f800000));
    }
    void Assign(U p,Data d) {
        SetBase(p,d);
        Word(p+0x150)=U(d.Blend());
        Word(p+0x154)=d.FirstTick();
        SetLink(p+0x158,{d.i+1});
        d.Fill(reinterpret_cast<void*>(p+0x184),44);
        if (d.Textured()) {
            U texture=fxvectors::New(d.Name().c_str());
            Word(texture+4)=2;
            Word(p+0x234)=Word(p+0x238)=texture;
        }
        d.Fill(reinterpret_cast<void*>(p+0x23c),2);
        Word(p+0x244)=0x41200000;
        Word(p+0x248)=U(d.WorldBlend());
        Word(p+0x24c)=d.Separate();
        Word(p+0x250)=d.Visible()+256*d.Refresh();
    }
    void Verify(U p,Data d) {
        CheckBase(p,d);
        Check(Word(p+0x150)==U(d.Blend()) && Word(p+0x154)==d.FirstTick());
        CheckLink(p+0x158,{d.i+1});
        d.Verify(reinterpret_cast<void*>(p+0x184),44);
        U tex=Word(p+0x234);
        Check(bool(tex)==d.Textured() && tex==Word(p+0x238));
        if (tex) Check(Word(tex+4)==2 && fxvectors::Name(tex)==d.Name());
        d.Verify(reinterpret_cast<void*>(p+0x23c),2);
        if (!d.Owned()) Check(Word(p+0x244)==0xc1200000);
        Check(Word(p+0x248)==U(d.WorldBlend()) && (Word(p+0x24c)&255u)==U(d.Separate()));
        Check((Word(p+0x250)&65535u)==d.Visible()+256u*d.Refresh());
    }
    template<class A> void Transfer(A& a,Data d,bool read) {
        Begin(a,read);
        U data[0x258/4]{},p=0,owner[2]{};
        if (!read || !d.Owned()) {
            p=Call(0x736190,{},{P(data)});
            Check(p==P(data));
            Defaults(p);
            if (d.Scripted()) Attach(p,read?0:d.i);
            if (read) {
                if (d.i%4) SetBase(p,{d.i+13});
                SetLink(p+0x158,{d.i+2});
                Word(p+0x244)=0xc1200000;
            } else Assign(p,d);
        }
        switch (d.i%5) {
        case 0:
            if (read) Check(Call(0x74f320,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a));
            else Check(Call(0x74f2c0,{P(owner),p},{P(&a)})==P(&a));
            Check(p && Word(p)==0x136dd24);
            break;
        case 1: Call(read?0x737760:0x737770,{},{P(&a),p,0,0}); break;
        case 2: case 3:
            if (read) Call(d.i%5==2?0x739b10:0x739cc0,{P(&a),p});
            else Call(d.i%5==2?0x739b20:0x739cd0,{p,0,0,0,0,P(&a)});
            break;
        default:
            if (read) Call(0x739f50,{P(&a),p});
            else Call(0x73a040,{0,0,0,0,0,P(&a)},{p});
            break;
        }
        if (read) Verify(p,d);
        for (U part=0;part<3;++part) {
            U target=p+(part==0?0:part==1?0x158:0x184);
            if (d.i%2) {
                if (read) Check(Call(0x73a150+part*64,{P(&a)},{target,P(owner)})==P(&a));
                else Check(Call(0x73a210+part*64,{0,0,0,0,0,P(&a)},{target,P(owner)})==P(&a));
            } else {
                if (read) Call(0x73a2d0+part*112,{0,0,0,0,P(&a)},{target,P(owner)});
                else Call(0x73a300+part*112,{},{P(&a),target,P(owner)});
            }
        }
        if (read) Verify(p,d);
        if (read && d.Owned()) Call(0x739990,{},{p});
        else if (d.i%2) Call(0x7373d0,{0,p},{0});
        else Call(0x737580,{},{p});
        Check(!Word(unit.Entity()+4) && !Word(plain.Obj()+4) && !state.Top());
        Check(!taskcounts32::Count(0x7394a0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,Data(i),false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,Data(i),true); }
    }
};
} // namespace fxbeam

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fxbase::Setup();
    for (auto f:{0x10671e0,0x10651f0,0x1065210,0x1065250,0x1065270,0x10652b0,0x10652d0,
                 0x1065310,0x1065330,0x1065370,0x1065390,0x1077190,0x10771b0}) Call(f);
    Call(0xb661b0);
    int code=anires::Run<fxbeam::Original>(argc>1?std::atoi(argv[1]):512,"fxbeam32.tmp");
    for (auto f:{0x10abb00,0x10abaa0,0x109ac20,0x109abc0,0x109ab90,0x109ab80,0x109ab50,
                 0x109ab40,0x109ab10,0x109aab0,0x109aa80,0x109aa70}) Call(f);
    fxbase::Finish();
    return code;
}
