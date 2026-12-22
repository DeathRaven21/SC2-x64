#include "influence_map.h"
#include "bvser.h"
#include "catalog_tree.h"
#include "../skirmalert_fixture.h"

namespace skirmalert {
using influence32::Word;
struct Original : influence32::Map {
    U sim[0xb70/4]{},army[0x320/4]{0x137c9bc},brain[0xe0/4]{},members[4]{};
    U ages[3]{0,side+1,side+1},terrain[6]{P(ages),0,0,0,side,side};
    U team[14]{},plan[0xfc/4]{},bases[3][0xac/4]{};
    rulecatalog::Tree map;
    explicit Original(Trial t) {
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(members);
        sim[0x93c/4]=sim[0x940/4]=P(members+4);
        Call(0xb7f3f0,{P(sim)+0x58});
        members[1]=P(army);
        army[2]=1;
        army[0x268/4]=P(sim);
        army[0x26c/4]=P(brain);
        brain[0x34/4]=P(army);
        brain[0xcc/4]=P(sim);
        brain[0xd4/4]=P(plan);
        plan[0x4c/4]=P(brain);
        plan[0x74/4]=P(team);
        for (U off:{0x100,0x120}) Call(0x402ec0,{0,P(army)+off});
        for (U j=0;j<4;++j) {
            U result[3]{};
            Call(0x404650,{0,0,0,0,j,P(result)},{P(army)+(j<2?0x100:0x120)});
        }
        Init(P(sim),P(army));
        for (U j=0;j<t.Count();++j) {
            Point p=t.Base(j);
            bases[j][0x68/4]=t.Active(j);
            std::memcpy(bases[j]+0xa0/4,&p,sizeof(p));
            map.Add(names[j],bases[j]);
        }
        map.Finish(P(plan)+0x54);
    }
    ~Original() {
        Call(0x976d00,{0,0,0,0,P(team)});
        Reset();
        for (U off:{0x100,0x120}) Call(0x402df0,{0,P(army)+off});
    }
    void Alert(U tick,Point p,float priority,float magnitude,U air) {
        sim[0x920/4]=tick;
        Call(0x9775b0,{0,0,0,0,P(army)},
             {P(team),Bits(p.x),Bits(p.y),Bits(p.z),Bits(priority),Bits(magnitude),air});
    }
    void Prune(U tick) {
        sim[0x920/4]=tick;
        Call(0x977640,{0,P(army)},{P(team)});
    }
    void Survey() {
        Call(0x961100,{},{P(plan)});
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        for (auto v:digest) Show(v);
    }
    void Print() {
        Show((team[12]-team[11])/32);
        for (U p=team[11];p!=team[12];p+=4) Show(Word(p));
    }
    void Sort(std::vector<Sample>& samples,const Point& origin,int budget) {
        auto heap=samples;
        Call(0x96db20,{},{P(samples.data()),P(samples.data()+samples.size()),U(budget),P(&origin)});
        if (!budget && heap.size()>32) {
            U first=P(heap.data()),end=first+20*heap.size();
            Call(0x972ad0,{},{first,end,P(&origin)});
            for (U last=end;last>first;last-=20) Call(0x974b40,{},{first,last,P(&origin)});
            for (U j=0;j<heap.size();++j)
                if (heap[j].value!=samples[j].value || heap[j].type!=samples[j].type ||
                    std::memcmp(&heap[j].position,&samples[j].position,12)) std::abort();
        }
        for (auto& s:samples) Show(s.value);
    }
};
} // namespace skirmalert

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x107e6d0);
    Call(0x107e6b0);
    return skirmalert::Run<skirmalert::Original>(argc,argv);
}
