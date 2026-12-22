#include "orig32.h"
#include "../ordergroups_fixture.h"

namespace ordergroups {
struct Original {
    U view[0x4f0/4]{},actors[8][3]{};
    U Set(U id) { return P(view)+0x4cc+12*id; }
    static U Word(U p) { return *reinterpret_cast<U*>(p); }
    Original() {
        for (U i=0;i<3;++i) Call(0x9c5d40,{0,0,0,0,Set(i)});
    }
    ~Original() {
        for (U i=3;i;--i) Call(0x9c69a0,{Set(i-1)});
        for (auto& actor:actors) Check(!actor[2]);
    }
    void Source(U mask) {
        U head=Word(Set(0)+4),out[3]{};
        Call(0x9c7590,{0,0,0,0,Set(0),P(out)},{Word(head),head});
        for (U i=0;i<8;++i) if (mask&(1u<<i))
            Call(0x9c5d70,{0,0,0,0,P(out)},{Set(0),P(actors[i])});
    }
    U step=0;
    void Copy(U dst,U src) {
        if (step++%4>=2) {
            Check(Call(0xa8fea0,{Set(dst)},{Set(src)})==Set(dst));
            return;
        }
        Call(dst==1 ? 0xa8c890:0xa8c8d0,{P(view)},{Set(src)});
    }
    void Trace() {
        U links[8][3]{};
        for (U j=0;j<3;++j) {
            U head=Word(Set(j)+4),n=0;
            for (U node=Word(head);node!=head;Call(0x74dd60,{0,0,P(&node)})) {
                U actor=Word(node+12),i=(actor-P(actors))/sizeof(actors[0]);
                Check(i<8 && actor==P(actors[i]) && Word(node+16)==actor+8 && ++n<=8);
                links[i][j]=node+16;
            }
            Check(n==Word(Set(j)+8));
        }
        for (U i=0;i<8;++i) {
            U n=0;
            for (U p=actors[i][2];p;p=Word(p+4)) {
                U j=0;
                while (j<3 && p!=links[i][j]) ++j;
                Check(j<3 && ++n<=3);
                std::putchar('1'+int(j));
            }
            std::putchar('.');
        }
    }
};
} // namespace ordergroups
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return ordergroups::Run<ordergroups::Original>(argc,argv);
}
