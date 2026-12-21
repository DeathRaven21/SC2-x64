#include "construction_maps.h"

namespace constructionmaps {
struct Original : Maps {
    U sim[0xb70/4]{0x1381b24};
    U type;
    Original() {
        for (U f:{0x107fdd0,0x1083b10,0x90c4f0,0x90c520,0x90d040,0x90c550,0x1083b30,0xb661b0}) Call(f);
        type=bptest::Describe(0x155d0f0,0x34);
        Check(type==Call(0x8807a0) && type==Call(0x90b310));
        bptest::Constructors(type);
        bptest::ReleaseType(type);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x90c4a0,{P(data)});
        Check(data[3]==1);
        for (U f:{0x90d020,0x90de00,0x90de10}) Call(f,{P(data)});
        for (U k=18;k<24;++k) Check(data[k]==Word(type+k*4));
        Call(0x90c460,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
        Utility temp;
        U ref[2]{};
        Check(Call(0x889700,{},{P(ref),P(&temp)})==P(ref));
        Check(Call(0x890b80,{},{P(ref)})==P(&temp));
    }
    ~Original() {
        Call(0x10b62c0);
        Call(0x10b6260);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            Writer a(f);
            attrs.Bind(a);
            U ref[]{P(sim),bvser32::Lookup(0x153feb4)},owner[2]{};
            Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
            Utility m;
            Fill(P(&m),{i});
            m.words[1]=i%3 ? P(sim):0;
            m.words[12]=i%4!=1;
            switch (i%5) {
            case 0:
                Check(Call(0x88fd50,{P(owner),P(&m)},{P(&a)})==P(&a));
                Check(Call(0x88fd50,{P(owner),0},{P(&a)})==P(&a));
                break;
            case 1: a.Write(type,&m); break;
            case 2: Call(0x90f830,{P(&m)},{P(&a)}); break;
            case 3: Call(0x9105d0,{P(&m)},{P(&a)}); break;
            case 4: Call(0x910e20,{P(&a)},{P(&m)}); break;
            }
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Reader a(f);
            attrs.Bind(a);
            U ref[]{P(sim),bvser32::Lookup(0x153feb4)},owner[2]{};
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            Utility m;
            Fill(P(&m),{i+7});
            U p=P(&m);
            switch (i%5) {
            case 0: {
                U empty=p;
                Check(Call(0x88fce0,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a) && p && p!=P(&m));
                Check(Call(0x88fce0,{P(owner),0,0,0,0,P(&a)},{P(&empty)})==P(&a) && !empty);
                break;
            }
            case 1: a.Read(type,&m); break;
            case 2: Call(0x90f820,{p},{P(&a)}); break;
            case 3: Call(0x9105c0,{p},{P(&a)}); break;
            case 4: Call(0x910d40,{P(&a)},{p}); break;
            }
            Check(Word(p+4)==(i%3 ? P(sim):0) && (Word(p+0x30)&255)==U(i%4!=1));
            Verify(p,{i});
            if (p!=P(&m)) Call(0x90ee90,{},{p});
        }
        std::printf("lookups %u\n",attrs.catalog.finds);
    }
};
} // namespace constructionmaps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<constructionmaps::Original>(argc>1?std::atoi(argv[1]):512,"constructionser32.tmp");
}
