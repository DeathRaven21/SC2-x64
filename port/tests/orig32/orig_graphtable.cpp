#include "orig32.h"
#include "../graphtable_fixture.h"

namespace tabletest {
U& Word(U ptr) { return *reinterpret_cast<U*>(ptr); }
struct Original {
    U nodes[11]{},edges[11]{},widths[11]{};
    Trace result;
    Original() {
        U dummy=0;
        Call(0xa2a590,{},{P(nodes),P(&dummy)});
        Call(0xa2a7c0,{},{P(edges),P(&dummy)});
        Call(0xa2aa20,{},{P(widths),P(&dummy)});
    }
    ~Original() {
        if (result.hash&1) {
            Call(0xa24030,{0,0,0,0,P(nodes)});
            Call(0xa24070,{P(edges)});
            Call(0xa240b0,{P(widths)});
        } else {
            Call(0xa2a790,{0,0,0,0,P(nodes+4)});
            Call(0xa2a750,{P(nodes+1)});
            Call(0xa2a9f0,{0,0,0,0,P(edges+4)});
            Call(0xa2a990,{P(edges+1)});
            Call(0xa2ad50,{0,0,0,0,P(widths+4)});
            Call(0xa2ad20,{P(widths+1)});
        }
        for (auto* t:{nodes,edges,widths}) Check(!(t[2]|t[3]|t[5]|t[6]|t[7]));
    }
    void Visit(Key key,U value) {
        U range[2]{};
        Call(0xa2a6c0,{P(&key),P(nodes)},{P(range)});
        U seen=range[0]!=nodes[2];
        Check(range[1]==(seen?Word(range[0]):nodes[2]));
        U node=Call(0xa29c90,{0,P(&key),P(nodes)});
        if (!seen) Word(node)=value;
        else Check(range[0]+16==node);
        result.Add(Word(node));

        U link=Call(0xa29e30,{P(&key)},{P(edges)});
        if (!Word(link)) Word(link)=value;
        result.Add(Word(link));
        U v[]{key.a,floats::Bits(float(value))},out[2]{};
        Call(0xa2ab30,{0,P(widths)},{P(out),P(v),widths[2]});
        Check((out[1]&255)==!seen);
        U entry=0;
        Call(0xa2aab0,{P(&key),P(widths)},{P(&entry)});
        Check(entry==out[0]);
        result.Add(Word(entry+12));
    }
    void ResetEdges() { Call(0xa29f10,{0,0,0,0,0,P(edges)}); }
    void Dump() {
        for (auto* t:{nodes,edges,widths}) {
            result.Add(t[3]);result.Add(t[9]);
            U head=t[2];
            for (U it=Word(head);it!=head;it=Word(it))
                result.Entry(Word(it+8),t==edges?Word(it+12):0,Word(it+(t==widths?12:16)));
        }
        result.Print();
    }
};
} // namespace tabletest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return tabletest::Run<tabletest::Original>(argc,argv);
}
