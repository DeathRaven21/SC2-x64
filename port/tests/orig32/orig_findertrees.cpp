#include "gsm_trees.h"
#include "../findertrees_fixture.h"

namespace gsmtrees {
struct Original {
    Tree filters,known;
    Original() {
        Call(0xafcf50,{0,0,0,0,P(&filters)});
        Call(0xafc0b0,{0,0,0,0,P(&known)});
        Check(filters.head && !filters.size && known.head && !known.size);
    }
    ~Original() {
        filters.Release(0xaf9090);
        known.Release(0xaf90c0);
    }
    void Insert(const ListingKey& key,bool fresh) {
        U pair[]{P(key.name.c_str()),P(key.text.c_str()),key.number,key.comparison,key.kind};
        U out[2]{};
        Check(Call(0xafbe90,{},{P(&filters),P(out),P(pair)})==P(out) && B(P(out)+4)==fresh);
        Check(Call(0xafc120,{P(&key.lobby),0,0,0,P(out)},{P(&known)})==P(out) &&
              B(P(out)+4)==fresh);
    }
    static std::vector<U> Path(Tree& tree,bool names) {
        auto path=tree.Nodes(names?0xafd570:0xafdfd0,names?0xafdd40:0xafddb0);
        if (!path.empty()) {
            Check(Call(names?0xafd8f0:0xafdf60,{tree.Root()})==path.front());
            Check(Call(names?0xafdee0:0xafdf40,{tree.Root()})==path.back());
            Check(path.front()==tree.First() && path.back()==tree.Last());
        }
        path.push_back(tree.head);
        return path;
    }
    void Show(U size) {
        Check(filters.size==size && known.size==size);
        std::printf(" |%u",size);
        auto names=Path(filters,true),ids=Path(known,false);
        for (U i=0;i<size;++i) {
            U n=names[i];
            ShowFilter(reinterpret_cast<const char*>(Word(n+12)),
                       reinterpret_cast<const char*>(Word(n+16)),Word(n+20),Word(n+24),Word(n+28));
        }
        for (U i=0;i<size;++i)
            ShowLobby((Lobby(Word(ids[i]+16))<<32)|Word(ids[i]+12));
    }
    void Erase(U first,U last,bool one) {
        auto erase=[&](Tree& tree,bool names) {
            auto path=Path(tree,names);
            U out=0;
            if (one) {
                Check(Call(names?0xafd610:0xafda00,{},{P(&tree),P(&out),path[first]})==P(&out));
            } else {
                Check(Call(names?0xafce90:0xafd2f0,{0,0,0,0,P(&tree),P(&out)},
                           {path[first],path[last]})==P(&out));
            }
            Check(out==path[last]);
        };
        erase(filters,true);
        erase(known,false);
    }
    void Test(Trial t) { Exercise(*this,t); }
};
} // namespace gsmtrees

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gsmadapter32::Prepare();
    return gsmtrees::Run<gsmtrees::Original>(argc,argv);
}
