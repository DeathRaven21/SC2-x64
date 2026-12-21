#include "influence_map.h"

namespace influence32 {
struct Original : Map {
    U heights[3]{},terrain[6]{};
    U sim[0xb70/4]{};
    U army[0x320/4]{0x137c9bc},armies[6]{};
    static void Blank() {
        for (U fn:{0x82c580,0x82c5b0,0x82c5e0,0x82c620}) {
            U scores[11];
            std::memset(scores,-1,sizeof scores);
            Call(fn,{P(scores)});
            U count=fn<0x82c5e0 ? 5:10;
            for (U i=0;i<count;++i) Require(scores[i]==0);
            Require(scores[count]==~0u);
        }
        U empty[12]{};
        Require(Call(0x82ce90,{},{P(empty)})==P(empty));
        Require(!empty[0] && !empty[4] && !empty[7] && empty[6] && !empty[9]);
        Call(0x82d820,{},{P(empty)});
        U cell[15]{};
        Require(Call(0x82c660,{},{P(cell)})==P(cell));
        Require(cell[1] && !cell[2] && !cell[4] && !cell[8] && !cell[12]);
        Call(0x82cb80,{P(cell)});
        for (int j=0;j<=10;++j) Require(!S(Call(0x82c740,{~0u,P(cell)},{U(j)})));
        Call(0x82c6d0,{P(cell)});
        Require(!cell[1] && !cell[2]);
        Require(Call(0x82ce90,{},{P(empty)})==P(empty));
        Call(0x82cf00,{P(empty+5)});
        Require(!empty[6] && !empty[7]);
    }
    Original(int w,int h,int count) {
        heights[1]=w+1;heights[2]=h+1;
        terrain[0]=P(heights);
        Restrict({0,0,w,h});
        army[0x268/4]=P(sim);
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(armies);
        sim[0x93c/4]=P(armies+count);
        sim[0x940/4]=P(armies+6);
        Init(P(sim),P(army));
        Require(raw[2]==U(w/32) && raw[3]==U(h/32));
    }
    ~Original() { Reset(); }
    void Restrict(Area a) {
        terrain[2]=a.x0;terrain[3]=a.z0;
        terrain[4]=a.x1;terrain[5]=a.z1;
    }
};
} // namespace influence32

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return influence::Cases<influence32::Original>(argc>1?std::atoi(argv[1]):4096);
}
