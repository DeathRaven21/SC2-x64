#include "entity_category.h"
#include "../entitycat_fixture.h"

namespace entitycat {
using category32::Category;
using bvser32::Word;
static U type,helper;
struct Original {
    rules32::Rules rules{0x70};
    Category v[2]{};
    static void Setup() {
        blueprint32::Register();
        rules32::RegisterRules();
        for (U f:{0x5b79c0,0x5bae30}) {
            U obj=Call(f);
            Check(obj==0x18d3294 && Word(obj+12)==0x5b7950 && Word(obj+16)==0x5b7980);
            Call(f==0x5b79c0 ? 0x5b79f0:0x5b7a20);
            Check(Word(obj+4)==obj+4 && Word(obj+8)==obj+4);
        }
        type=category32::RegisterCategory();
        helper=Call(0x5bfa50);
        Check(helper==0x18d3378);
        for (U t:{helper,type})
            std::printf("%s/%u ",reinterpret_cast<char*>(Call(bvser32::Slot(t,3),{0,t})),Word(t+12));
        std::putchar('\n');
        for (U i=0;i<3;++i) {
            U t[26]{};
            Call(0xb5cb00,{0,P(t)});
            if (i==0) Call(0x606b20,{P(t)});
            if (i==1) {
                Call(0x606ff0,{0,P(t)});
                for (U f:{0x607010,0x607030}) Call(f,{P(t)});
            }
            if (i==2)
                for (U f:{0x607430,0x607440,0x607450}) Call(f,{P(t)});
            if (i!=2) for (int j:{2,3,5,7}) Check(t[j]==Word(type+4*j));
            for (U j=18;j<24;++j) Check(t[j]==Word(type+4*j));
            Call(i==0 ? 0x606aa0 : i==1 ? 0x606ae0:0x607050,{0,P(t),0,0,P(t)},{0});
        }
        Call(0x6076d0,{},{0});
    }
    Original(U i) {
        for (U j=0;j<2;++j) {
            v[j].Init();
            U addr=i&(1u<<j) ? P(&rules):0;
            Call(0x590a70,{P(v+j),addr});
            Check(v[j].helper==addr);
        }
    }
    ~Original() { for (auto& x:v) x.Reset(); }
    void Add(U j,U ordinal) { std::putchar(v[j].Add(ordinal) ? '+':'-'); }
    void Show(Category& c) {
        U first[3]{},last[3]{};
        U p=P(&c);
        Check(Call(0x606db0,{0,0,0,0,P(first)},{p})==P(first));
        Check(Call(0x606df0,{P(last),p})==P(last));
        Check((!c.helper || c.helper==P(&rules)) && first[0]==c.helper && last[0]==c.helper);
        Check(first[1]==p+8 && last[1]==p+8);
        Trace(c.helper,bool(Call(0x606de0,{p})&255),first[2],last[2],c.first,c.begin,c.end);
    }
    void Operations() {
        Show(v[0]); Show(v[1]);
        Category t{};
        U p=P(&t),a=P(v),b=P(v+1);
        for (U op:{0x6081b0,0x608250,0x6082f0}) {
            Check(Call(op,{0,a},{p,b})==p);
            Show(t);
            t.Reset();
        }
        Check(Call(0x5909c0,{0,p},{a})==p);
        Check(Call(0x606d80,{b,0,0,0,0,p})==p);
        Show(t);
        Check(Call(0x590a20,{a,0,0,0,p})==p);
        Check(Call(0x606da0,{b,0,0,0,p})==p);
        Show(t);
        Check(Call(0x590a00,{b+8,0,0,0,p+8})==p+8);
        Show(t);
        t.Reset();
    }
    void Copies() {
        for (auto& source:v) {
            Category place{};
            Check(!Call(0x7d96c0,{0,P(&source)},{0}));
            Call(0x7d96c0,{0,P(&source)},{P(&place)});
            Check(place.begin!=source.begin && place.helper==source.helper);
            Show(place);
            place.Reset();
            Show(source);
        }
        U ref[2]{};
        Check(Call(0x608430,{P(v),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==P(v) && ref[1]==type && Call(0x608460,{P(ref)})==P(v));
        for (int j=0;j<4;++j) {
            U out[2]{};
            Category t{};
            switch (j) {
            case 0: Call(Word(type+72),{},{P(out)}); break;
            case 1: Call(Word(type+76),{},{P(out),P(ref)}); break;
            case 2: Call(Word(type+84),{},{P(out),P(&t)}); break;
            case 3: Call(Word(type+88),{},{P(out),P(&t),P(ref)}); break;
            }
            Check(out[0] && out[1]==type && (j<2 || out[0]==P(&t)));
            Show(*reinterpret_cast<Category*>(out[0]));
            Call(Word(type+(j<2 ? 80:92)),{},{out[0]});
        }
        for (U f:{0x607710,0x607770}) {
            U out[2]{};
            Call(f,{},{P(out),0,P(ref)});
            Check(!out[0] && out[1]==type);
        }
    }
    void Save(FILE* file) {
        bvser32::Writer a(file);
        rules.Bind(a);
        U w=P(&a);
        Check(Call(0x5d5b90,{v[0].helper,w},{0})==w);
        Check(Call(0x6083b0,{0,0,0,0,0,w},{P(v),0})==w);
        Call(0x6085a0,{},{w,P(v+1),0});
        for (auto& c:v) a.Write(type,&c);
    }
    void Load(FILE* file) {
        bvser32::Reader a(file);
        rules.Bind(a);
        U r=P(&a),got=0;
        Check(Call(0x5d5b30,{0,0,0,0,r,P(&got)})==r && got==v[0].helper);
        Check(Call(0x6083f0,{r},{P(&got),0})==r && got==v[0].helper);
        Call(0x608570,{0,0,0,0,r},{P(&got),0});
        Check(got==v[1].helper);
        Category t{};
        t.Init();
        for (int j=0;j<2;++j) {
            a.Read(type,&t);
            Show(t);
        }
        t.Reset();
    }
};
} // namespace entitycat

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return entitycat::Run<entitycat::Original>(argc,argv,"entitycat32.tmp");
}
