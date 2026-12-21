#include "marker_records.h"
#include "graph_archive.h"

namespace markerrecords {
struct Original : Records {
    U sim[0xb70/4]{0x1381b24};
    U type;
    static bool Setup() {
        grapharchive::RegisterGraphs();
        Call(0x107fdd0);
        return false;
    }
    Original():Records(Setup()) {
        for (U f:{0x1083dc0,0x914760,0x914790,0x9158d0,0x9147c0,0x1083de0,0xb661b0}) Call(f);
        type=bptest::Describe(0x155d11c,40);
        Check(type==Call(0x8807c0) && type==Call(0x911d90));
        bptest::Constructors(type);
        bptest::ReleaseType(type);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(type);
        Call(0x914710,{P(data)});
        Check(data[3]==1);
        for (U f:{0x9158b0,0x916fa0,0x916fb0}) Call(f,{P(data)});
        for (U k=18;k<24;++k) Check(data[k]==Word(type+k*4));
        Call(0x9146d0,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
        U words[10]{},ref[2]{};
        U p=Call(0x911df0,{},{P(words)});
        Check(p==P(words) && !words[4] && !words[8] && words[9]==0x41200000);
        Check(Call(0x8898b0,{},{P(ref),p})==P(ref) && ref[0]==p && ref[1]==type);
        Check(Call(0x890bc0,{},{P(ref)})==p);
        Call(0x913f20,{},{p});
    }
    ~Original() {
        Call(0x10b6750);
        Call(0x10b66f0);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Writer a(f);
            U ref[]{P(sim),Lookup(0x153feb4)},owner[2]{};
            Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
            marker32::Utility m(i%3 ? P(sim):0);
            m.words[0]=0x1388190;
            Call(0x911e60,{m.obj+8});
            Call(0x914aa0,{0,0,0,0,m.obj+8});
            Fill(m.obj+8,{i});
            porder::Graph graph;
            grapharchive::Fill(m,graph,{i+2});
            switch (i%4) {
            case 0:
                Check(Call(0x88fdf0,{P(owner),m.obj},{P(&a)})==P(&a));
                Check(Call(0x88fdf0,{P(owner),0},{P(&a)})==P(&a));
                break;
            case 1: a.Write(type,m.words); break;
            case 2: Call(0x91a990,{m.obj},{P(&a)}); break;
            case 3: Call(0x91b740,{P(&a)},{m.obj}); break;
            }
        }
    }
    void Load(FILE* f,U n) {
        U p=0;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Reader a(f);
            U ref[]{P(sim),Lookup(0x153feb4)},owner[2]{};
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            switch (i%4) {
            case 0: {
                if (p) Call(0x918330,{},{p});
                p=0;
                Check(Call(0x88fd80,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a) && p);
                U empty=p;
                Check(Call(0x88fd80,{P(owner),0,0,0,0,P(&a)},{P(&empty)})==P(&a) && !empty);
                break;
            }
            case 1: a.Read(type,reinterpret_cast<void*>(p)); break;
            case 2: Call(0x91a980,{p},{P(&a)}); break;
            case 3: Call(0x91b6a0,{P(&a)},{p}); break;
            }
            bptest::CheckObject(p,type);
            Check(Word(p+4)==(i%3 ? P(sim):0));
            Verify(p+8,{i});
            grapharchive::Verify(p+20,{i+2});
        }
        if (p) Call(0x918330,{},{p});
    }
};
} // namespace markerrecords

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<markerrecords::Original>(argc>1?std::atoi(argv[1]):512,"markerser32.tmp");
}
