#include "bvser.h"
#include "../influencevec_fixture.h"

namespace influencevec {
using bvser32::Word;
struct Vector {
    U pad,start,end,cap;
};
struct Original {
    U sim[0xc0/4]{};
    Vector cells{};
    Original() { Call(0xb7f3f0,{P(sim)+0x58}); }
    ~Original() { Call(0x832730,{},{P(&cells)}); }
    void Reserve(U n) {
        Require(Call(0x8326f0,{0,0,0,0,n,P(&cells)})&255);
        Require(cells.cap-cells.start==60*n);
    }
    U Cell(U i) { return cells.start+i*60; }
    void Resize(U n) {
        Call(0x831330,{},{P(&cells),n});
        Require(cells.end==Cell(n));
    }
    void Fill(U i,U seed,U n) {
        U g=Cell(i);
        Word(Call(0x8301f0,{g,0,0,0,0,P(&seed)}))=seed;
        for (U offset:{12,28,44}) {
            U p=g+offset;
            bool floats=offset==44;
            U width=floats ? 40:20;
            Require(Call(floats ? 0x832120:0x831f20,{0,0,0,0,n+2,p})&255);
            for (U j=0;j<n;++j) {
                Data data(seed+j);
                U sample=floats ? P(data.decay):offset==12 ? P(data.a):P(data.b);
                U pos=Word(p+4)+width*(j/2),it=0;
                Require(Call(floats ? 0x8320b0:0x831eb0,{0,0,0,0,0,p},{P(&it),pos,sample})==P(&it));
                Require(it==pos && Word(p+8)==Word(p+4)+width*(j+1));
            }
            if (offset!=28) {
                Call(floats ? 0x831860:0x831690,{},{p,n-1});
                Call(floats ? 0x831860:0x831690,{},{p,n});
            }
            Vector copy{};
            Call(floats ? 0x837860:0x8376f0,{P(&copy)},{p});
            Require(copy.start!=Word(p+4) && copy.end-copy.start==width*n);
            Call(floats ? 0x832170:0x831f70,{0,0,0,0,P(&copy)});
            Require(!copy.start && !copy.end && !copy.cap);
        }
    }
    void Insert(U pos,U source) {
        U it=0;
        Require(Call(0x832610,{0,0,0,0,0,P(&cells)},{P(&it),Cell(pos),Cell(source)})==P(&it));
        Require(it==Cell(pos));
    }
    void Shift(U n) {
        Require(Call(0x836630,{},{Cell(1),Cell(n),Cell(0)})==Cell(n-1));
        Require(Call(0x836bb0,{},{Cell(0),Cell(n-2),Cell(n)})==Cell(2));
        reinterpret_cast<S*>(Word(Cell(n-2)+16))[4]=12;
        Require(Word(Cell(n-2)+16)!=Word(Cell(n-4)+16));
    }
    void Snapshot(U count) {
        Vector copy{};
        Require(Call(0x8379b0,{},{P(&copy),P(&cells)})==P(&copy) && copy.end-copy.start==60*count);
        for (U j=0;j<count;++j) {
            U scratch[15]{},v=P(scratch),p=copy.start+60*j;
            if (j%3==2) Require(Call(0x838bc0,{0,0,v},{p,p+60})==v+60);
            else Call(j%3 ? 0x838d40:0x839700,{0,p},{v});
            U node=Word(Word(v+4)+4),id=Word(node+12);
            Require(Word(v+8)==1 && id==Word(node+16) && Word(v+16)!=Word(Cell(j)+16));
            Call(0x835c40,{P(&id),P(sim)});
            Show(id);
            for (U a=Word(v+16),b=Word(v+32),f=Word(v+48);a<Word(v+20);a+=2,b+=2,f+=4) {
                Call(0x835c60,{a,P(sim)});
                Call(0x835c60,{b,P(sim)});
                Call(0x835c40,{f,P(sim)});
            }
            Call(0x82d7a0,{v});
        }
        Call(0x832730,{},{P(&copy)});
    }
    static void Pop(std::vector<Sample>& v,Sample extra,U pos) {
        U n=v.size();
        v.resize(n+1);
        Vector temp{0,P(v.data()),P(v.data()+n),P(v.data()+n+1)};
        U it=0;
        Call(0x832970,{0,0,0,0,0,P(&temp)},{P(&it),P(v.data()+pos),P(&extra)});
        Require(it==P(v.data()+pos) && temp.end==temp.cap);
        for (U size=n+1;size;--size) Call(0x83a210,{},{temp.start,P(v.data()+size),0});
    }
    void Summarize(const std::vector<Sample>& v) {
        U x=0,y=0;
        for (auto& p:v) {
            Call(0x835c80,{P(&p.position),P(sim)});
            Call(0x835c60,{P(&p.value),P(sim)});
            Call(0x835c40,{P(&p.type),P(sim)});
            Call(0x835980,{P(&x)},{U(p.type)});
            Call(0x838b00,{P(&x),P(&y)});
            Show(y);
        }
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        for (U word:digest) Show(word);
    }
};
} // namespace influencevec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return influencevec::Cases<influencevec::Original>(argc>1 ? std::atoi(argv[1]):256);
}
