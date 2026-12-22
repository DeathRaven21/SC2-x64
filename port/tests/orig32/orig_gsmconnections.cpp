#include "session_storage.h"
#include "gsm_trees.h"
#include "../gsmconnections_fixture.h"

namespace gsmtrees {
struct OriginalConnections {
    gsmadapter32::Adapter adapter;
    Tree& rows=*reinterpret_cast<Tree*>(gsmadapter32::link+0x54);
    void Receive(U,const std::vector<unsigned char>& data) {
        gsmplayer::Message message(0x89,U(data.size()));
        std::memcpy(message.start+3,data.data(),data.size());
        adapter.Dispatch(message,0);
    }
    static void ShowTree(const Tree& tree) {
        if (tree.size) {
            Check(Call(0xaf5b70,{tree.Root()})==tree.Last());
            Check(Call(0xaf5b90,{tree.Root()})==tree.First());
        }
        Rows result;
        for (U p:tree.Nodes(0xaf58a0,0xaf5840)) {
            auto& row=result[Word(p+12)];
            auto& keys=*reinterpret_cast<Tree*>(p+16);
            for (U node:keys.Nodes(0xaf4c60,0xaf5790)) {
                Check(B(node+16)==1);
                Check(row.insert(Word(node+12)).second);
            }
        }
        Check(result.size()==tree.size);
        ShowRows(result);
    }
    void Show(Trial t) {
        Tree copy;
        Check(Call(0xaf18c0,{0,0,0,0,P(&copy)})==P(&copy));
        auto nodes=rows.Nodes(0xaf58a0,0xaf5840);
        Check(nodes.size()==t.Count());
        for (auto n:t.Order(11)) {
            U result[2]{},pair=nodes[n]+12;
            Check(Call(0xaf3f80,{P(&copy)},{P(result),pair})==P(result) && (result[1]&255));
            Check(Call(0xaf3f80,{P(&copy)},{P(result),pair})==P(result) && !(result[1]&255));
            Check(Word(result[0]+20)!=Word(nodes[n]+20));
        }
        ShowTree(rows);
        if (copy.size) {
            auto path=copy.Nodes(0xaf58a0,0xaf5840);
            U dst=path.back()+16,src=path.front()+16;
            Check(Call(0xae96e0,{dst},{src})==dst);
            Check(Call(0xae96e0,{dst},{dst})==dst);
            struct Entry { U id;Tree keys; } entry{Word(path.back()+12),{}};
            Check(Call(0xaf4cb0,{},{P(&entry.keys),dst})==P(&entry.keys));
            Check(entry.keys.head!=Word(dst+4) && entry.keys.size==Word(dst+8));
            Call(0xaf25c0,{P(&entry)});
            Check(!entry.keys.head && !entry.keys.size);
            ShowTree(copy);
            path.push_back(copy.head);
            U out=0,a=copy.size/4,b=copy.size-copy.size/4;
            Check(Call(0xaf4040,{0,0,0,0,P(&copy),P(&out)},{path[a],path[b]})==P(&out));
            Check(out==path[b]);
        }
        ShowTree(copy);
        copy.Release(0xae5090);
    }
    void Test(Trial t) { Connections(*this,t); }
};
} // namespace gsmtrees
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    storage32::Release(0xaf4cb0,0xaf4d1f,0xaf4d22,0xa39490);
    storage32::Release(0xaf4d40,0xaf4dcf,0xaf4dd6,0xa39340);
    storage32::Release(0xaf54c0,0xaf5543,0xaf5547,0xbbc8a0);
    storage32::Blocks(0xaf6420,32,1,{0xaf5485,0xaf54e8});
    gsmadapter32::Prepare();
    return gsmtrees::Run<gsmtrees::OriginalConnections>(argc,argv);
}
