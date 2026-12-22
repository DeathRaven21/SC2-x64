#include "bvser.h"
#include "statvalues.h"
#include "../gsmplayerscore_fixture.h"

namespace gsmplayerscore {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void Report(U p,U count) {
    Fields(Word(p)|(Id(Word(p+4))<<32),Word(p+0x58),Byte(p+0x5c),int(Word(p+0x60)),
           Word(p+0x64),reinterpret_cast<const U*>(p+8),count);
}
struct Original {
    U tree[3]{};
    Original() {
        U empty[26];
        std::memset(empty,0x5a,sizeof(empty));
        Call(0xad45b0,{P(empty)});
        Report(P(empty),0);
        auto head=tree[1]=Call(0xae0a90);
        Word(head)=Word(head+4)=Word(head+8)=head;
        Byte(head+0x75)=1;
    }
    ~Original() { Call(0xad7840,{P(tree)});Check(!tree[1] && !tree[2]); }
    void Add(Trial t,U n) {
        U player[41]{},army[0x1e4/4]{},table[3]{},score[26]{};
        player[0]=U(t.User(n));
        player[1]=U(t.User(n)>>32);
        player[4]=t.Player(n);
        player[9]=U(t.Team(n));
        Byte(P(army)+0x1e0)=t.Defeated(n);
        Call(0x892100,{0,0,0,0,P(table)});
        U key=n;
        U dest=Call(0x87f980,{0,P(table)},{P(&key)});
        for (U k=0;k<21;++k) if (t.Present(n,k)) {
            stats32::Text label{};
            stats32::Init(label,labels[k]);
            Word(Call(0x513ee0,{0,P(&label)},{dest}))=Bits(t.Value(n,k));
            stats32::Take(label);
        }
        Call(0xad7870,{0,0,0,0,P(score),dest},{P(player),P(army)});
        U pos=0;
        Check(Call(0xadce20,{P(score),0,0,0,0,P(&pos)},{P(tree)})==P(&pos));
        Check(pos!=tree[1] && Word(pos+0x64)==t.Player(n));
        Report(pos+12,Word(dest+8));
        Call(0x871830,{P(table)});
    }
    void Show() {
        U head=tree[1],node=Word(head);
        std::printf(" [%u]",tree[2]);
        if (tree[2]) {
            Check(Call(0xae0a10,{Word(head+4)})==node);
            Check(Call(0xae0db0,{Word(head+4)})==Word(head+8));
        }
        for (U j=0;j<tree[2];++j) {
            Check(node!=head);
            std::printf(".%u",Word(node+0x64));
            Call(0xadf300,{0,0,P(&node)});
        }
        Check(node==head);
        for (U j=0;j<tree[2];++j) {
            if (j%3==0) Call(0xae0e20,{0,0,P(&node)});
            else Check(Call(j%3==1?0xadf2e0:0xae0b30,{0,0,0,0,P(&node)})==P(&node));
            Check(node!=head);
            std::printf("r%u",Word(node+0x64));
        }
        Check(node==Word(head));
    }
    void Erase(U first,U last) {
        U start=Word(tree[1]),out=0;
        for (U i=0;i<first;++i) Call(0xadf300,{0,0,P(&start)});
        U after=start;
        for (U i=first;i<last;++i) Call(0xadf300,{0,0,P(&after)});
        Call(0xadefe0,{0,0,0,0,P(tree),P(&out)},{start,after});
        Check(out==after);
    }
};
} // namespace gsmplayerscore

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return gsmplayerscore::Run<gsmplayerscore::Original>(argc,argv);
}
