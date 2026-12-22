#include "custom_ai_menu.h"
#include "../customairelease_fixture.h"

namespace customairelease {
using customaimenu::self;
static std::vector<U> removed;
static void __thiscall Remove(U* node,U flags) {
    Check(flags==1);
    removed.push_back(node[1]);
}
struct Original {
    customaimenu::Menu menu;
    U scene[24]{},nodes[4][7][20]{},items[4][54]{},methods[1]{P(reinterpret_cast<void*>(Remove))};
    U live=0;
    static void Setup() { bvser32::Redirect(); }
    Original() { Field(self+16)=P(scene); }
    ~Original() {
        Check(!live && scene[2]==scene[3]);
        if (scene[2]) Call(0xbbc8a0,{},{scene[2]});
    }
    void Add(U kind) {
        ++live;
        constexpr U size[]{44,40,56,56},where[]{0x98,0xc8,0x84,0x9c};
        constexpr U offset[4][7]{{4,5,6,8,7,9,10},{3,4,5,7,8,9},{3,4,5,6},{3,4,5,6}};
        auto* item=items[kind];
        item[2]=kind;
        U row=Call(0xefe00e,{},{size[kind]});
        std::memset(reinterpret_cast<void*>(row),0,size[kind]);
        if (kind>=2) Call(0xc3b3d0,{},{row});
        item[where[kind]/4]=row;
        for (U j=0;j<count[kind];++j) {
            auto* node=nodes[kind][j];
            node[0]=P(methods);node[1]=node[19]=kind*16+j;
            Field(row+4*offset[kind][j])=P(node);
            Call(0xb210f0,{0,0,0,0,0,P(scene)},{P(node)});
        }
    }
    void Release(const std::vector<U>& ids) {
        U owner[4]{};
        std::vector<U> expected;
        for (auto id:ids) {
            U item=P(items[id]);
            Call(0xc3bf10,{0,0,P(owner),0,0,P(&item)});
            for (U j=0;j<count[id];++j) expected.push_back(16*id+j);
            --live;
        }
        removed.clear();
        Call(0xc33410,{0,0,0,0,self},{owner[0],owner[1],owner[2],owner[3]});
        Check(removed==expected);
    }
    void TraceLayers() {
        std::printf(" [%u]",live);
        for (U p=scene[2];p!=scene[3];p+=4) Trace(Field(Field(p)+4));
    }
};
} // namespace customairelease

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return customairelease::Run<customairelease::Original>(argc,argv);
}