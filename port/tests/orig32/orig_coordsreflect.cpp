#include "bvser.h"
#include "../coordsreflect_fixture.h"

namespace coordsreflect {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
struct Slots {
    U startup,exit,descriptor,lookup,helper,base,unlink,load,save,plain,del;
};
constexpr Slots records[]={
    {0x1067e70,0x109d310,0x1534644,0x543640,0x542aa0,0x5433d0,0x542ad0,0x542a40,0x542a70,0x5429f0,0x542990},
    {0x1067ed0,0x109d3a0,0x1534664,0x543660,0x542cc0,0x543430,0x542cf0,0x542c60,0x542c90,0x542c10,0x542bb0},
    {0x1067f30,0x109d430,0x1534684,0x543680,0x542eb0,0x543490,0x542ee0,0x542e80,0x542e90,0x542e30,0x542dd0},
    {0x1067f90,0x109d4c0,0x15346a0,0x5436a0,0x5430a0,0x5434f0,0x5430d0,0x543070,0x543080,0x543020,0x542fc0},
    {0x1067ff0,0x109d550,0x15346c0,0x5436c0,0x5432e0,0x543550,0x543310,0x5432b0,0x5432c0,0x543220,0x5431c0}
};
constexpr U offsets[]{0,2,3,12,18};
static U types[5];
const char* Name(U t) { return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})); }

struct Original {
    static void Setup() {
        bvser32::Redirect();
        for (U f:{0xb5d550,0xb5dbb0,0xb5e800,0xb6fe20,0xb703a0,0x51c3f0,0x51c5f0,
                  0x1067e10,0x1067e30,0x542a30,0x542c50,0x542e70,0x543060}) Call(f);
        for (auto& s:records) {
            for (U f:{s.helper,s.unlink,s.base,s.unlink+0x30,s.startup,s.startup+0x20}) Call(f);
        }
        Call(0xb661b0);
        Check(Call(0x543ee0)==Lookup(0x15346e0));
        for (int i=0;i<5;++i) {
            auto& s=records[i];
            U t=types[i]=Call(s.lookup);
            Check(t && t==Lookup(s.descriptor));
            Check(Word(t+20)==s.save && Word(t+28)==s.load);
            Describe(Name(t),Word(t+8),Word(t+12));
            for (U p=Word(t+0x3c);p<Word(t+0x40);p+=20) {
                Field(reinterpret_cast<const char*>(Word(p)),Name(Word(p+4)),Word(p+8),Word(p+12),Word(p+16)!=0);
            }
            for (int j=0;j<6;++j) Check(!Word(t+0x48+4*j));
        }
    }
    static void Finish() {
        for (int i=4;i>=0;--i) {
            auto& s=records[i];
            for (U f:{s.plain,s.del}) {
                U tmp[26]{};
                Call(0xb5cb00,{0,P(tmp)});
                tmp[0]=Word(types[i]);
                Call(f,{0,P(tmp),0,0,P(tmp)},{0});
                Check(tmp[0]==0x131f4a4);
            }
            Call(s.exit+0x60);
            Call(s.exit);
            Check(Word(types[i])==0x131f4a4);
        }
        Call(0x109d2e0);
        Call(0x109d2d0);
    }
    static void Save(FILE* file,Words& v) {
        bvser32::Writer a(file);
        U w=P(&a),p=P(v.data());
        for (int i=0;i<5;++i) a.Write(types[i],v.data()+offsets[i]);
        Call(0x5438e0,{0,0,0,0,w,p});
        Call(0x543920,{0,0,0,0,w,p+8});
        Call(0x5439f0,{},{w,p+12});
        Call(0x543b30,{},{w,p+48});
        Call(0x543c70,{0,0,0,0,w,p+72});
        Call(0x541920,{0,w,p+8});
        Check(Call(0x543cf0,{0,p+10,0,0,w})==w);
        Check(Call(0x543d80,{0,0,0,0,0,w},{p+12,0})==w);
        Check(Call(0x543dc0,{0,0,0,0,0,w},{p+44,0})==w);
        Call(0x543e30,{},{w,p+28,0});
        Call(0x543ea0,{},{w,p+44,0});
    }
    static void Load(FILE* file) {
        bvser32::Reader a(file);
        Words v;
        v.fill(0xdeadbeef);
        U r=P(&a),p=P(v.data());
        for (int i=0;i<5;++i) a.Read(types[i],v.data()+offsets[i]);
        Check(v[21]==0xdeadbeef);
        floats::Print(v);
        v.fill(0x33221100);
        Call(0x5438c0,{p,0,0,0,r});
        Call(0x543900,{p+8,0,0,0,r});
        Call(0x543940,{r},{p+12});
        Call(0x543ab0,{r},{p+48});
        Call(0x543c20,{p+72,0,0,0,r});
        Check(v[21]==0x33221100);
        floats::Print(v);
        v={};
        Call(0x541910,{0,r,p+8});
        Check(Call(0x543ce0,{0,p+10,0,0,r})==r);
        Check(Call(0x543d00,{r},{p+12,0})==r);
        Check(Call(0x543d40,{r},{p+44,0})==r);
        floats::Print(v);
        Call(0x543e00,{0,0,0,0,r},{p+28,0});
        Call(0x543e70,{0,0,0,0,r},{p+44,0});
        floats::Print(v);
    }
};
} // namespace coordsreflect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return coordsreflect::Run<coordsreflect::Original>(argc,argv,"coordsreflect32.tmp");
}
