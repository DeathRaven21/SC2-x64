#include "session_storage.h"
#include "gsm_trees.h"

namespace gsmtrees {
struct OriginalPeers {
    gsmadapter32::Adapter owner;
    U peers[maxPeers]{};

    void ReadGame(U i) {
        gsmgame::Record game,copy;
        gsmgame::Fill(P(&game),i);
        gsmgame::Runtime(P(&game),false);
        gsmgame::Fill(P(&copy),i+1);
        auto read=[&] { return bool(Call(0xaeea40,{0,0,0,0,gsmadapter32::link},{P(&copy)})&255); };
        Check(!read());
        gsmgame::Verify(P(&copy),i+1);
        U manager=Call(0xad5420,{},{P(&game),i});
        Check(manager);
        gsmadapter32::Field(0x28)=manager;
        Check(read());
        gsmgame::Verify(P(&copy),i);
        gsmgame::Runtime(P(&copy),true);
        gsmadapter32::Field(0x28)=0;
        Call(bvser32::Slot(manager,2),{0,manager},{1});
        Check(!read());
        gsmgame::Verify(P(&copy),i);
    }

    void Show(const Tree& tree) {
        auto nodes=tree.Nodes(0xaf4c60,0xaf5790);
        Check(Call(0xaf1490,{P(&tree)})==tree.size);
        Check(bool(Call(0xaf14a0,{0,P(&tree)})&255)==nodes.empty());
        if (!nodes.empty()) {
            Check(Call(0xaf2b50,{tree.Root()})==tree.First());
            Check(Call(0xaf2b30,{tree.Root()})==tree.Last());
        }
        std::printf(" |");
        for (auto node:nodes) std::printf("%x.%u,",Word(node+12),Word(Word(node+16)));
    }
    void Test(Trial t) {
        ReadGame(t.i);
        auto& original=*reinterpret_cast<Tree*>(gsmadapter32::link+0x48);
        for (auto n:t.Order()) {
            peers[n]=n;
            U pair[]={t.Key(n),P(peers+n)},out[2]{};
            Check(Call(0xaf14b0,{P(&original)},{P(out),P(pair)})==P(out) && (out[1]&255));
            Check(Call(0xaf14b0,{P(&original)},{P(out),P(pair)})==P(out) && !(out[1]&255));
        }
        Show(original);
        Tree copy;
        Check(Call(0xaeea30,{P(&original),0,0,0,P(&copy)})==P(&copy));
        Check(copy.head!=original.head && copy.size==original.size);
        auto nodes=copy.Nodes(0xaf4c60,0xaf5790);
        for (U j:t.Order(5)) {
            if (j%3!=0) continue;
            U out=0;
            Check(Call(0xaf1570,{},{P(&copy),P(&out),nodes[j]})==P(&out));
            Check(out==(j+1==nodes.size()?copy.head:nodes[j+1]));
        }
        Show(copy);
        Tree range;
        Check(Call(0xaf13b0,{},{P(&range),P(&copy)})==P(&range));
        auto path=range.Nodes(0xaf4c60,0xaf5790);
        path.push_back(range.head);
        U a=range.size/3,b=(range.size+1)*2/3,out=0;
        Check(Call(0xaf3cc0,{0,0,0,0,P(&range),P(&out)},{path[a],path[b]})==P(&out));
        Check(out==path[b]);
        Show(range);
        range.Release(0xaf2be0);
        copy.Release(t.i%2?0xae5060:0xaf1440);
        Show(original);
        Call(0xaf1830,{P(&original)});
        Show(original);
    }
};
} // namespace gsmtrees
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Release(0xaf13b0,0xaf141f,0xaf1422,0xaf2be0);
    storage32::Release(0xaf3d80,0xaf3e0f,0xaf3e16,0xaf28b0);
    storage32::Blocks(0xaf6240,24,1,{0xaf3e65,0xaf3ea5});
    gsmadapter32::Prepare();
    return gsmtrees::Run<gsmtrees::OriginalPeers>(argc,argv);
}
