#include "bvser.h"
#include "../intelhandle_fixture.h"

namespace intelhandle {
using bvser32::Word;
struct Original {
    U counts[gridCount][3]{};
    U heights[3]{0,width+1,height+1},map[1]{P(heights)},grid[gridCount][9]{};
    U armies[3][0x280/4]{},db[3][0x80/4]{},list[3]{},sim[0x948/4]{};
    U slots[12]{},intel=P(slots),allies=0;
    Original(const Input& a) {
        for (U j=0;j<gridCount;++j) {
            counts[j][1]=counts[j][2]=1;
            U g=P(grid[j]);
            Check(Call(0x53b890,{},{g,P(map),1+j%3})==g);
        }
        for (U i=0;i<3;++i) {
            auto army=list[i]=P(armies[i]);
            Word(army)=0x137c9bc; Word(army+0x270)=P(db[i]);
            *db[i]=0x136722c; db[i][12]=army;
            for (U j=0;j<8;++j) {
                U index=GridIndex(i,j);
                db[i][16+2*j]=P(grid[index]);
                db[i][17+2*j]=P(counts[index]);
                ++counts[index][1];
            }
        }
        allies=a.allies;
        Word(list[0]+0x108)=P(&allies);
        Word(list[0]+0x10c)=P(&allies)+4;
        sim[0x938/4]=P(list); sim[0x93c/4]=P(list+3);
        // Exercise the heap-owned InitIntel cleanup on alternate trials.
        if (a.flags&1) {
            intel=Call(0xefe00e,{},{sizeof slots});
            Check(intel!=0);
            std::memset(reinterpret_cast<void*>(intel),0,sizeof slots);
        }
        if (a.empty) Check(Call(0x89e050,{},{intel})==intel);
        else {
            U b[14]{a.radii[3],a.radii[4],a.radii[5],a.radii[1],a.radii[2],
                    (a.flags&1)|((a.flags&2)<<7)|((a.flags&4)<<14),
                    a.radii[6],a.radii[7],a.radii[8],0,a.flags&16,a.flags&8,0,a.flags&32};
            Check(Call(0x89dc50,{0,0,0,0,P(b)},{intel,P(sim),P(db)})==intel);
        }
    }
    ~Original() {
        for (auto& g:grid) {
            Call(0x53ba70,{0,0,0,0,P(g+4)});
            Call(0x53ba10,{P(g+1)});
        }
    }
    void Add() { Call(0x89e600,{0,0,0,0,0,intel}); }
    void Enable(U j) { Call(0x89e0f0,{j,intel}); }
    void Disable(U j) { Call(0x89e120,{j,intel}); }
    void Available(U j,bool b) { Call(0x89e0c0,{j,intel},{U(b)}); }
    void SetRadius(U j,U radius) { Call(0x89e150,{j,intel},{radius}); }
    void Delay(U j,float delay) { Call(0x89e190,{j,intel,0,0,0,0,Bits(delay)}); }
    void Move(Vec p,U tick) { Call(0x89e620,{0,0,0,0,0,intel},{P(&p),tick}); }
    void Place(Vec p,U tick) { Call(0x89e650,{},{intel,P(&p),tick}); }
    void Advance(U ticks) { for (auto& g:grid) Call(0x53b920,{0,0,0,0,0,P(g)},{ticks}); }
    void Create(U j,U radius) { Call(0x89e1d0,{0,j,0,0,P(db),radius},{intel,P(sim)}); }
    void Destroy() {
        if (intel==P(slots)) Call(0x89e0b0,{intel});
        else Call(0x77fde0,{P(&intel)});
        intel=0;
        Call(0x77fde0,{P(&intel)});
    }
    void Handle(Vec p,U tick) {
        for (U j=0;j<9;++j) if (auto h=Word(intel+4*j)) {
            Call(0x89dad0,{0,0,0,0,h});
            Vec zero{};
            Call(0x89daa0,{0,h}); // disabled, must leave the grid unchanged
            Call(0x89db20,{h,0,0,0,0,0,Bits(0.375f)});
            Call(0x89f320,{P(&zero),h,0,0,0,tick});
            Call(0x89dab0,{0,h});
            Call(0x89f320,{P(&p),h,0,0,0,tick+1});
            Call(0x89db00,{11,h});
        }
    }
    void Trace() const {
        for (U j=0;j<14;++j) {
            Write(Call(0x89e0d0,{j,intel})&255);
            Write(Call(0x89e170,{j,intel}));
            Write(CallSSE(0x89e1b0,{j,intel}));
            if (j<9) {
                auto h=Word(intel+4*j);
                Write(U(bool(h)));
                if (h) {
                    Write(&Word(h+4),12); Write(Word(h+0x14));
                    Check((Call(0x89daf0,{h})&255)==(Word(h+0x18)&255));
                    Check(Call(0x89db10,{h})==Word(h+0x10));
                    Check(CallSSE(0x89db30,{h})==Word(h+0x1c));
                }
            } else {
                auto* b=reinterpret_cast<const unsigned char*>(intel+0x12+j*2);
                Write(U(b[0]));Write(U(b[1]));
            }
        }
    }
    void Grids() const {
        for (auto& ref:counts) Write(ref[1]);
        for (auto& g:grid) {
            Write(reinterpret_cast<const void*>(g[1]),g[2]*g[3]);
            Write((g[6]-g[5])/20);
            if (g[6]>g[5]) Write(reinterpret_cast<const void*>(g[5]),g[6]-g[5]);
        }
    }
};
} // namespace intelhandle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return intelhandle::Run<intelhandle::Original>(argc,argv);
}
