#include "bvser.h"
#include "../budgettree_fixture.h"

namespace budgettree {
using bvser32::Word;
struct Original {
    U manager[0x78/4]{},values[3]{},targets[8][0x34/4]{};
    U maps[3]{P(values),P(manager)+8,P(manager)+20};
    Original() {
        Check(Call(0x9533e0,{},{P(manager)})==P(manager));
        Check(Call(0x956cb0,{0,0,0,0,P(values)})==P(values));
    }
    ~Original() {
        Call(0x956d50,{P(values)});
        Call(0x9534a0,{maps[1]});
        Call(0x9534d0,{maps[2]});
    }
    static U Bits(U n) { return floats::Bits(Amount(n)); }
    void Insert(U k,U n) {
        U pair[6]{k,Bits(n)},result[2]{};
        for (U kind=0;kind<3;++kind) {
            if (kind==1) pair[1]=P(targets[n%8]);
            if (kind==2) {
                pair[1]=n%10;
                for (U j=2;j<6;++j) pair[j]=Bits(n+j-1);
            }
            U method=kind==0 ? 0x958e40:kind==1 ? 0x959310:0x959750;
            Check(Call(method,{maps[kind]},{P(result),P(pair)})==P(result));
            Check(Word(result[0]+12)==k);
            Emit(result[1]&255);
        }
    }
    U Size(U kind) const { return Word(maps[kind]+8); }
    void Erase(U kind,U index) {
        U map=maps[kind],head=Word(map+4),node=Word(head),next=0;
        U step=kind==0 ? 0x959b30:kind==1 ? 0x959bd0:0x959f30;
        for (U j=0;j<index;++j) Call(step,{0,0,P(&node)});
        Check(node!=head);
        U method=kind==0 ? 0x95a670:kind==1 ? 0x95ab10:0x9570e0;
        Check(Call(method,{},{map,P(&next),node})==P(&next));
        Emit(next==head);
        if (next!=head) Emit(Word(next+12));
    }
    void Dump(U kind) const {
        U head=Word(maps[kind]+4),node=head,count=Size(kind);
        Emit(count);
        if (!count) return;
        U low=kind==0 ? 0x95a9c0:kind==1 ? 0x95ae60:0x9583b0;
        U high=kind==0 ? 0x95b360:kind==1 ? 0x95b3d0:0x958390;
        U prev=kind==0 ? 0x95b060:kind==1 ? 0x95b0e0:0x95b160;
        Check(Call(low,{Word(head+4)})==Word(head));
        Check(Call(high,{Word(head+4)})==Word(head+8));
        for (U j=0;j<count;++j) {
            Call(prev,{0,0,P(&node)});
            Check(node!=head);
            U data=kind==2 ? Call(0x958b00,{P(&node)}):node+12;
            Check(data==node+12);
            Emit(Word(data));
            if (kind==1) Emit((Word(data+4)-P(targets))/sizeof(*targets));
            else for (U i=1;i<=(kind==2 ? 5u:1u);++i) Emit(Word(data+4*i));
        }
        Check(node==Word(head));
    }
};
} // namespace budgettree

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return budgettree::Cases<budgettree::Original>(argc,argv);
}
