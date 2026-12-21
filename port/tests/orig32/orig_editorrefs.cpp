#include "vector_length.h"
#include "bvser.h"
#include "../editorrefs_fixture.h"

namespace editorrefs {
using bvser32::Word;
struct Original {
    U items[11]{};
    U slots[4]{},v=P(slots);
    U owners[4][0x17c/4]{},links[7][2]{};
    static void Setup() { bvser32::Redirect(); }
    static void Finish() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x74da00);Check(vector32::captured);
    }
    void Reserve(U n) {
        if (n) {
            slots[1]=slots[2]=Call(0x74de60,{0,n});
            slots[3]=slots[1]+4*n;
        }
    }
    void Insert(U at,U source,U id) {
        U value=P(items+id),out=0;
        U src=source==~0u?P(&value):slots[1]+4*source;
        Check(Call(0x74d370,{0,0,0,0,0,v},{P(&out),slots[1]+4*at,src})==P(&out));
        Check(out==slots[1]+4*at);
    }
    void Show() {
        for (U p=slots[1];p!=slots[2];p+=4) std::printf("%x",(Word(p)-P(items))/4);
        U copy[11]{},src=Word(slots[1]);
        Check(Call(0x74d430,{0,0,P(&src),0,11,P(copy)})==P(copy+11));
        for (U ptr:copy) Check(ptr==src);
        Call(0x74d0f0,{0,0,0,0,v});
        Check(!slots[1] && !slots[2] && !slots[3]);
    }
    void Link(U kind,U i,U owner) {
        Call(kind?0x74d260:0x74d1a0,{P(links[i]),owner<4?P(owners[owner]):0});
    }
    void Drop(U kind,U i) {
        Call(kind?0x74d240:0x74d060,{0,P(links[i])});
        // The destructor removes the link without clearing the dead slot.
        links[i][0]=links[i][1]=0;
    }
    void Chains(U kind) const {
        U count=0;
        for (auto& target:owners) {
            U h=P(target)+(kind?0x178:4);
            std::putchar('/');
            for (U link=Word(h);link;link=Word(link+4)) {
                U i=(link-P(links))/8;
                Check(i<7 && Word(link)==h && ++count<=7);
                std::printf("%u",i);
            }
        }
    }
    void Selection(U size,U shape) {
        U sentinel[7]{},nodes[11][7]{},end=P(sentinel);
        sentinel[6]=0x101;
        U root=shape==0?0:shape==1?size-1:size/2;
        for (U j=0;j<size;++j) {
            auto* node=nodes[j];
            node[0]=j<=root && j?P(nodes[j-1]):end;
            node[2]=j>=root && j+1<size?P(nodes[j+1]):end;
            node[3]=j;
            node[4]=j%3?P(owners[j%4])+8:0;
        }
        for (U fn:{0x74dc40,0x74dc20}) {
            U it[]{end,Call(fn,{P(nodes[root])})};
            U p=Call(0x74d2c0,{P(it)});
            std::printf(" %u.%u",Word(it[1]+12),p?(p-P(owners))/sizeof(owners[0])+1:0);
        }
    }
};
} // namespace editorrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return editorrefs::Run<editorrefs::Original>(argc,argv);
}
