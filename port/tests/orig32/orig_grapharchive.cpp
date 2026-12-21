#include "graph_archive.h"

namespace grapharchive {
struct Original {
    U node,tree,graph,nodes,trees;
    Original() {
        Redirect();
        for (U f:{0x912020,0x912050,0x914f30,0x912080,0x912210,0x912240,0x914f90,0x912270,
                  0x912400,0x912430,0x914ff0,0x912460}) Call(f);
        RegisterGraphs();
        Call(0xb661b0);
        node=bptest::Describe(0x153fb90,0x50);
        tree=bptest::Describe(0x153fbb0,0x2c);
        graph=bptest::Describe(0x1563a88,0x14);
        nodes=bptest::Describe(0x1563b38,12);
        trees=bptest::Describe(0x1563c60,12);
        Check(Call(0x62ad00)==node && Call(0x631790)==node);
        Check(Call(0x62ad60)==tree && Call(0x6319c0)==tree && Call(0x911c60)==graph);
        Check(Call(0x91afe0)==nodes && Call(0x91b000)==trees);
        for (U t:{node,tree,graph,nodes,trees}) bptest::ReleaseType(t);
        for (U fn:{0x911fa0,0x912190,0x912380}) {
            U data[26]{};
            Call(0xb5cb00,{0,P(data)});
            Call(fn,{0,0,0,0,P(data)});
            Check(data[0]==0x131f4a4);
        }
    }
    ~Original() {
        for (U f:{0x10b6810,0x10b67e0,0x10b6960,0x10b6900,0x10b6620,0x10b65c0,
                  0x10b6590,0x10b6530,0x10b6500,0x10b64a0}) Call(f);
    }
    void Transfer(U a,bool read,U g,Data d) {
        auto field=[&](U p,U load,U save,U readField,U saveField) {
            U owner[2]{};
            if (d.i&1) {
                if (read) Check(Call(load,{a},{p,P(owner)})==a);
                else Check(Call(save,{0,0,0,0,0,a},{p,P(owner)})==a);
            } else if (read) Call(readField,{0,0,0,0,a},{p,P(owner)});
            else Call(saveField,{},{a,p,P(owner)});
        };
        field(g,0x91c2b0,0x91c330,0x91c470,0x91c4a0);
        if (!d.Active()) return;
        U t=First(g),p=First(t);
        Word(p+0x40)=p;
        Word(p+0x44)=porder::Bits(d.Distance());
        Word(p+0x48)=porder::Bits(d.Penalty());
        Word(p+0x4c)=1;
        field(p,0x919900,0x919940,0x91a2d0,0x91a300);
        Check(Word(p+0x40)==p && Word(p+0x4c)==1 && Word(p+0x44)==porder::Bits(d.Distance()) &&
              Word(p+0x48)==porder::Bits(d.Penalty()));
        field(t+4,0x91a610,0x91a650,0x91af00,0x91af30);
        field(t,0x919980,0x9199c0,0x91a340,0x91a370);
        field(g+4,0x91a690,0x91a6d0,0x91af70,0x91afa0);
    }
    void Save(FILE* f,U n) {
        Writer a(f);
        marker32::Utility u{0};
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            porder::Graph sample;
            Fill(u,sample,{i});
            Transfer(P(&a),false,u.obj+20,{i});
        }
    }
    void Load(FILE* f,U n) {
        Reader a(f);
        U raw[5]{};
        U g=Call(0x911cc0,{},{P(raw)});
        Check(g==P(raw));
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Transfer(P(&a),true,g,{i});
            Verify(g,{i});
            bptest::Lexical(trees,g+4);
            if (Word(g+12)) {
                bptest::Lexical(nodes,First(g)+4);
                U tmp[11]{};
                Check(Call(0x9119f0,{0,0,0,0,P(tmp)})==P(tmp));
                Check(Call(0x914820,{P(tmp)+4},{First(g)+4})==P(tmp)+4 && tmp[3]==3);
                Call(0x631990,{P(tmp)+4});
                Check(!tmp[3] && Word(tmp[2])==tmp[2]);
                Call(0xbbc8a0,{},{tmp[2]});
            }
        }
        Call(0x914a50,{g+4});
        Call(0x911e90,{g});
    }
};
} // namespace grapharchive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<grapharchive::Original>(argc>1?std::atoi(argv[1]):512,"grapharchive32.tmp");
}
