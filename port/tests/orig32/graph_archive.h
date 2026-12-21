#pragma once
#include "waypoint_graph.h"
#include "../grapharchive_fixture.h"

namespace grapharchive {
using namespace bvser32;
inline void RegisterGraphs() {
    Redirect();
    for (U f:{0xb5d550,0xb5e800,0xb5ea60,0x1066fe0,0x1067000,0x1068a30,
              0x1083c20,0x1083c40,0x1083c80,0x1083ca0,0x1083ce0,0x1083d00,
              0x1083e20,0x1083e40}) Call(f);
}
inline void Fill(marker32::Utility& u,porder::Graph& graph,Data d) {
    u.words[5]=0x13881fc;
    u.words[9]=porder::Bits(d.Distance());
    graph.Attach(u,d.Name(),d.Active(),d.Position(0),d.Position(1),d.Position(2),d.Penalty());
    if (d.Active()) for (auto& node:graph.node) {
        node[10]=0x1362c84;
        node[26]=P(node)+40;
        node[29]=1;
    }
}
inline std::string Text(U p) {
    auto* s=reinterpret_cast<reftest::Text*>(p);
    return std::string(reftest::Data(*s),s->size);
}
inline U First(U obj) { return Word(Word(obj+8))+40; }
inline void Verify(U g,Data d) {
    bptest::CheckObject(g,Lookup(0x1563a88));
    Check(Word(g+16)==porder::Bits(d.Distance()) && Word(g+12)==U(d.Active()));
    if (!d.Active()) return;
    U tree=First(g);
    bptest::CheckObject(tree,Lookup(0x153fbb0));
    Check(Text(tree-28)==d.Name() && Text(tree+16)==d.Name() && Word(tree+12)==3);
    U head=Word(tree+8),entry=Word(head);
    for (U i=0;i<3;++i) {
        U node=entry+40;
        bptest::CheckObject(node,Lookup(0x153fb90));
        auto name=std::string(1,char('A'+i));
        Check(Text(node-28)==name && Text(node+4)==name);
        auto p=d.Position(i);
        Check(!std::memcmp(&p,reinterpret_cast<void*>(node+0x20),sizeof(p)));
        Check(Word(node+0x3c)==porder::Bits(i==1?d.Penalty():0));
        Check(!Word(node+0x40) && !(Word(node+0x4c)&255));
        Check(Word(node+0x34)-Word(node+0x30)==28*U(i<2));
        if (i<2) Check(Text(Word(node+0x30))==std::string(1,char('B'+i)));
        Call(0x636030,{0,0,P(&entry)});
    }
    Check(entry==head);
}
} // namespace grapharchive
