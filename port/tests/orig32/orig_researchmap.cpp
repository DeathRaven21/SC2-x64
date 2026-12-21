#include "army_research.h"
#include "blueprint_types.h"
#include "../researchmap_fixture.h"

namespace researchmap {
using namespace armyresearch32;
static U defType,modsType,defsType,syncType;
struct Def {
    U words[12]{};
    U Object() { return P(words); }
    Def() {
        U ref[2]{};
        Call(0x8153c0,{},{P(ref),Object()});
        Verify(ref[0]==Object() && ref[1]==defType);
    }
    ~Def() { Call(0x8154c0,{},{Object()}); }
};
struct Original {
    rules32::Rules rules{0x3c};
    U defs[3]{},sync[3]{};
    Def sample;

    static void Setup() {
        blueprint32::Register();
        rules32::RegisterRules();
        category32::RegisterCategory();
        for (U helper:{0x80b310,0x811ef0}) {
            U p=Call(helper);
            Verify(p==0x18e2e94 && Word(p+12)==0x80b2e0 && Word(p+16)==0x80b2f0);
            Call(helper==0x80b310 ? 0x80b340:0x80b370);
            Verify(Word(p+4)==p+4 && Word(p+8)==p+4);
        }
        for (U f:{0x106c0e0,0x106c100,0x107d990,0x107d9b0,0x107dab0,0x107dad0,0x107daf0,0xb661b0})
            Call(f);
        defType=bptest::Describe(0x1558be8,48);
        modsType=bptest::Describe(0x1558c28,12);
        defsType=bptest::Describe(0x1558cf0,12);
        syncType=bptest::Describe(0x1558d68,12);
        Verify(Lookup(0x153f458));
        Verify(Call(0x81bd20)==modsType && Call(0x81bd40)==defsType && Call(0x81bd60)==syncType);
        Verify(Word(defType+20)==0x80b2f0 && Word(defType+28)==0x80b2e0);
        for (U i=0;i<2;++i) {
            U temp[26]{};
            Call(0xb5cb00,{0,P(temp)});
            if (!i) Call(0x80b2b0,{P(temp)});
            else {
                Call(0x811eb0,{P(temp)});
                Call(0x811ed0,{P(temp)});
            }
            for (U j=18;j<24;++j) Verify(temp[j]==Word(defType+4*j));
            Call(0x80b270,{0,0,0,0,P(temp)});
        }
    }
    static void Finish() {
        for (U t:{defType,modsType,defsType,syncType}) bptest::ReleaseType(t);
        for (U f:{0x10afbd0,0x10afc00,0x10afc30,0x10afcc0,0x10afd20,0x10afd80,0x10afa50,0x10af9f0})
            Call(f);
    }
    Original() {
        InitMap(P(defs),true);
        InitMap(P(sync),false);
    }
    ~Original() {
        ReleaseMap(P(sync),false);
        ReleaseMap(P(defs),true);
    }
    void Fill(U def,const Input& s,U seed) {
        Word(def)=seed;
        Word(def+4)=~seed;
        auto name=s.Name(seed);
        Call(0x405770,{0,def+20},{P(name.data()),U(name.size())});
        s.Modifiers(seed,[&](U key,U value) {
            struct Pair { U key,pad; category32::Category c; } pair{key,0,{}};
            pair.c.Init();
            if (value&1) pair.c.helper=P(&rules);
            s.Members(value,[&](U n) { Verify(pair.c.Add(n)); });
            U result[2]{};
            Call(0x8117c0,{def+8},{P(result),P(&pair)});
            Verify(result[1]&255);
            pair.c.Reset();
        });
    }
    void Add(const Input& s,U i) {
        U seed=s.Seed(i);
        U pair[13]{s.Key(i)},ref[2]{},out[2]{};
        Call(0x8153c0,{},{P(ref),P(pair+1)});
        Fill(P(pair+1),s,seed);
        Call(0x812400,{P(defs)},{P(out),P(pair)});
        Show(out[1]&255);
        Call(0x8154c0,{},{P(pair+1)});
        U values[]{s.Key(i),seed,~seed};
        Call(0x8115a0,{P(sync)},{P(out),P(values)});
        Show(out[1]&255);
    }
    void Describe(U def) {
        Show(Word(def));Show(Word(def+4));
        auto& name=*reinterpret_cast<reftest::Text*>(def+20);
        Show(name.size);
        for (U j=0;j<name.size;++j) std::printf("%02x",unsigned(reftest::Data(name)[j]));
        bptest::Lexical(modsType,def+8);
        Walk(def+8,[&](U,U value) {
            Show(Word(value));
            auto& c=*reinterpret_cast<category32::Category*>(value+8);
            Verify(!c.helper || c.helper==P(&rules));
            Show(!!c.helper);Show(c.first);
            for (auto* p=c.begin;p<c.end;++p) Show(*p);
        });
    }
    void Copies(U p) {
        U ref[]{p,defType},copy[2]{},place[12]{};
        Call(0x815310,{},{P(copy),P(ref)});
        Verify(copy[0] && copy[1]==defType && Word(copy[0]+12)!=Word(p+12));
        Describe(copy[0]);
        Call(0x8153a0,{},{copy[0]});
        Call(0x815450,{},{P(copy),P(place),P(ref)});
        Verify(copy[0]==P(place) && copy[1]==defType && Word(copy[0]+12)!=Word(p+12));
        Describe(copy[0]);
        Call(0x8154c0,{},{copy[0]});
        Call(0x815260,{},{P(copy)});
        Verify(copy[0] && copy[1]==defType && Word(copy[0])==0 && Word(copy[0]+16)==0);
        Call(0x8153a0,{},{copy[0]});
    }
    void Populate(const Input& s) {
        for (U i=0;i<s.Size();++i) Add(s,i);
        Fill(sample.Object(),s,s.Seed(27));
        Copies(sample.Object());
    }
    void Write(FILE* f,const Input& s) {
        bvser32::Writer a(f);rules.Bind(a);
        U w=P(&a),p=sample.Object(),owner[2]{};
        if (s.index%4==3) {
            Call(0x81bbf0,{},{w,P(defs),P(owner)});
            Call(0x81bc60,{},{w,P(sync),P(owner)});
        } else if (s.index&1) {
            a.Write(defsType,defs);
            a.Write(syncType,sync);
        } else {
            Call(0x813a00,{},{w,P(defs),0,P(owner)});
            Call(0x813bf0,{},{w,P(sync),0,P(owner)});
        }
        switch (s.Mode()) {
        case 0:a.Write(defType,sample.words);break;
        case 1:Call(0x80b2f0,{},{w,p,0,P(owner)});break;
        case 2:Call(0x81a6d0,{0,0,0,0,0,w},{p});break;
        case 3:Call(0x8176f0,{p,0,0,0,0,w});break;
        case 4:Call(0x819660,{p,0,0,0,0,w});break;
        case 5:Verify(Call(0x818060,{0,0,0,0,0,w},{p,P(owner)})==w);break;
        case 6:Call(0x818fa0,{},{w,p,P(owner)});break;
        }
        if (s.index&1) Verify(Call(0x81b030,{0,0,0,0,0,w},{p+8,P(owner)})==w);
        else Call(0x81b8b0,{},{w,p+8,P(owner)});
        U value[]{s.Seed(50),s.Seed(51)};
        Verify(Call(0x8180e0,{0,0,0,0,0,w},{P(value),P(owner)})==w);
        Call(0x819010,{},{w,P(value),P(owner)});
    }
    void Read(FILE* f,const Input& s) {
        bvser32::Reader a(f);rules.Bind(a);
        U r=P(&a),owner[2]{};
        Add(s,30);
        if (s.index%4==3) {
            Call(0x81bbc0,{0,0,0,0,r},{P(defs),P(owner)});
            Call(0x81bc30,{0,0,0,0,r},{P(sync),P(owner)});
        } else if (s.index&1) {
            a.Read(defsType,defs);
            a.Read(syncType,sync);
        } else {
            Call(0x8137c0,{},{r,P(defs),0,P(owner)});
            Call(0x813ad0,{},{r,P(sync),0,P(owner)});
        }
        bptest::Lexical(defsType,P(defs));
        bptest::Lexical(syncType,P(sync));
        Walk(P(defs),[&](U key,U def){ Show(key);Describe(def); });
        Walk(P(sync),[&](U key,U v){ Show(key);Show(Word(v));Show(Word(v+4)); });
        Def restored;
        U p=restored.Object();
        Fill(p,s,s.Seed(26));
        switch (s.Mode()) {
        case 0:a.Read(defType,restored.words);break;
        case 1:Call(0x80b2e0,{},{r,p,0,P(owner)});break;
        case 2:Call(0x81a660,{r,p});break;
        case 3:Call(0x8176e0,{r,p});break;
        case 4:Call(0x819650,{r,p});break;
        case 5:Verify(Call(0x818020,{r},{p,P(owner)})==r);break;
        case 6:Call(0x818f70,{0,0,0,0,r},{p,P(owner)});break;
        }
        Describe(p);
        if (s.index&1) Verify(Call(0x81aff0,{r},{p+8,P(owner)})==r);
        else Call(0x81b880,{0,0,0,0,r},{p+8,P(owner)});
        Describe(p);
        U value[2]{};
        Verify(Call(0x8180a0,{r},{P(value),P(owner)})==r);
        Verify(value[0]==s.Seed(50) && value[1]==s.Seed(51));
        value[0]=value[1]=0;
        Call(0x818fe0,{0,0,0,0,r},{P(value),P(owner)});
        Verify(value[0]==s.Seed(50) && value[1]==s.Seed(51));
    }
};
} // namespace researchmap

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return researchmap::Cases<researchmap::Original>(
        argc>1 ? std::atoi(argv[1]):256,"researchmap32.tmp");
}
