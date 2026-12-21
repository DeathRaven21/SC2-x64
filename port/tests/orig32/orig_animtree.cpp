#include "animtree.h"
#include "../animtree_fixture.h"
#include <vector>

namespace animtest {
using tree32::Tree;
using tree32::Word;
using tree32::Lookup;

struct Driver : anim32::Fixture {
    rules32::Rules rules{0xa0};
    Tree tree{};
    void Metadata() {
        anim32::Enum(Lookup(0x1536098),0x71bfd0);
        anim32::Metadata(Lookup(0x1535f14),8,0x5566a0);
        anim32::Metadata(Lookup(0x1535f44),32,0x5568b0);
        anim32::Metadata(Lookup(0x1535f78),64,0x556a90);
        anim32::Metadata(Lookup(0x1535eec),116,0x556d90);
        anim32::Fields(Lookup(0x1535f44),0x5568f0,2);
        anim32::Fields(Lookup(0x1535eec),0x556dd0,2);
        const U type[]={0x1535fa8,0x1536098,0x1535f14,0x1536028};
        for (U i=0;i<4;++i) Check(Call(0x559860+i*0x20)==Lookup(type[i]));
        Check(Call(0x55b170)==Lookup(0x1535eec) && Call(0x55b1c0)==Lookup(0x1535eec));
        U data[]={~0u,~0u};
        Check(Call(0x556590,{P(data)})==P(data) && !data[0] && !data[1]);
        tree32::Transition transition{};
        Check(Call(0x556760,{0,0,0,0,P(&transition)})==P(&transition));
        Check(!transition.name.size && transition.target==-1);
        Call(0x557e50,{0,0,0,0,P(&transition)});
        tree32::State state{};
        state.node=0x12345678;
        Check(Call(0x556930,{},{P(&state)})==P(&state));
        Check(state.id==-1 && state.parent==-1 && state.node==0x12345678);
        Check(!state.name.size && !state.transitions.begin && !Word(P(&state.data)) && !state.data.start);
        Call(0x557e80,{0,0,0,0,P(&state)});
        Call(0x1068800);
        Check(!Word(0x18d09fc));
    }
    void Make(const std::string& name) {
        tree.Make(rules,name);
        Check(!tree.states.begin && tree.start==-1);
    }
    void Apply() { tree.bp.Load(vm); }
    void Drop(bool alt) {
        if (alt) Call(0x556c10,{0,0,0,0,P(&tree)});
        else Call(0x556bb0,{0,P(&tree)},{0});
    }
};

struct Ser {
    rules32::Rules rules{0xa0};
    U type=Lookup(0x1535eec);
    std::vector<Tree*> trees;
    void Helpers() {
        for (U fn:{0x556e10u,0x556e60u,0x557520u,0x556e90u,0x556f20u,0x556f50u,0x557580u,0x556f80u,
                   0x5575e0u,0x5575f0u}) Call(fn);
        Check(Word(type+0x10)==0x556e40 && Word(type+0x18)==0x556fb0 && Word(type+0x50)==0x559130);
    }
    void Save(FILE* file,int n) {
        bvser32::Writer out(file);
        rules.Bind(out);
        for (int i=0;i<n;++i) {
            auto* tree=static_cast<Tree*>(std::calloc(1,sizeof(Tree)));
            tree->Make(rules,ArchiveName(i,false));
            trees.push_back(tree);
            U ref[]={P(tree),type};
            for (int j=0;j<2;++j) Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(ref),1,0});
        }
    }
    void Load(FILE* file,int n) {
        bvser32::Reader in(file);
        rules.Bind(in);
        for (int i=0;i<n;++i) {
            rules.reply=i%3 ? P(trees[i]) : 0;
            for (int j=0;j<2;++j) {
                U info=Call(0xb66610,{},{P(&in),0});
                Check(Word(info)==rules.reply && Word(info+4)==type && Word(info+16)==2);
            }
            Check(rules.finds==i+1 && !rules.resolves);
            std::printf("%d %s\n",rules.finds,rules.lookup.c_str());
        }
    }
    void Drop() {
        for (auto* tree:trees) Call(Word(type+0x50),{},{P(tree)});
        Call(Word(type+0x50),{},{0});
        Check(!Word(Call(0x5488b0)+0x24));
    }
};
} // namespace animtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    tree32::RegisterTree();
    int result=animtest::Trees<animtest::Driver>(argc,argv);
    if (argc<=1 || std::string(argv[1])!="--input")
        result=animtest::Archives<animtest::Ser>(argc>1 ? std::atoi(argv[1]) : 128,"animtree32.tmp");
    for (uint32_t a:{0x10aa9e0u,0x109e680u,0x109e530u,0x109e500u,0x109e4a0u,0x109e440u,0x109e3e0u,
                     0x109e380u,0x10a1950u}) Call(a);
    return result;
}
